#include <WiFi.h>
#include <WiFiClient.h>
#include "esp_camera.h"
#include "esp_eap_client.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "board_config.h"
#include "esp_http_server.h"
#include "Interface.h"

// PWM/motor configuration
const int freq = 15000;
const int joystick_resolution = 256;

volatile int vertical = 0, horizontal = 0;
int count = 0;

void startCameraServer();
void setupLedFlash();

// Server Address
httpd_handle_t server = NULL;


/* Starts Web Server */
void startWebServer()
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 8080;
    config.ctrl_port = 8081;

    if (httpd_start(&server, &config) == ESP_OK)
    {

        httpd_uri_t index_uri = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = index_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(server, &index_uri);

        httpd_uri_t joystick_uri = {
            .uri = "/joystick",
            .method = HTTP_POST,
            .handler = joystick_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(server, &joystick_uri);

        httpd_uri_t led_uri = {
            .uri = "/led",
            .method = HTTP_GET,
            .handler = led_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(server, &led_uri);

        Serial.println("HTTP server started successfully.");
    }
    else
    {
        Serial.println("Error starting HTTP server!");
    }
}


/* LED Task */
void LedTask(void *pvParameters)
{
    vTaskDelay(pdMS_TO_TICKS(500));

    for (;;)
    {
        ledcDetach(4);
        pinMode(4, OUTPUT);
        digitalWrite(4, led);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


/* Camera Task */
void CameraTask(void *pvParameters)
{
    camera_config_t config;

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;

    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;

    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;

    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;

    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;

    config.xclk_freq_hz = 20000000;

    config.frame_size = FRAMESIZE_UXGA;
    config.pixel_format = PIXFORMAT_JPEG;

    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_PSRAM;

    config.jpeg_quality = 12;
    config.fb_count = 1;

    if (config.pixel_format == PIXFORMAT_JPEG)
    {
        if (psramFound())
        {
            config.jpeg_quality = 10;
            config.fb_count = 2;
            config.grab_mode = CAMERA_GRAB_LATEST;
        }
        else
        {
            config.frame_size = FRAMESIZE_SVGA;
            config.fb_location = CAMERA_FB_IN_DRAM;
        }
    }

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK)
    {
        Serial.printf("Camera init failed with error 0x%x", err);
        return;
    }

    sensor_t *s = esp_camera_sensor_get();

    if (s->id.PID == OV3660_PID)
    {
        s->set_vflip(s, 1);
        s->set_brightness(s, 1);
        s->set_saturation(s, -2);
    }

    if (config.pixel_format == PIXFORMAT_JPEG)
    {
        s->set_framesize(s, FRAMESIZE_QVGA);
    }

#if defined(LED_GPIO_NUM)
    setupLedFlash();
#endif

    startCameraServer();

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


/* Motor Task */
void MotorTask(void *pvParameters)
{
    for (;;)
    {
        count++;
        if (count % 500 == 0)
        {
            Serial.printf("\nx: %.2f and y: %.2f\n", (float)x, (float)y);
            count = 0;
        }

        int horizontal = int(x);
        int vertical = int(y);

        int deadzone = 10;

        if (abs(horizontal) < deadzone) horizontal = 0;
        if (abs(vertical) < deadzone) vertical = 0;

        if (vertical >= 90)
        {
            vertical = 100;
            horizontal = 0;
        }
        else if (vertical <= -90)
        {
            vertical = -100;
            horizontal = 0;
        }

        if (horizontal >= 90)
        {
            vertical = 0;
            horizontal = 100;
        }
        else if (horizontal <= -90)
        {
            vertical = 0;
            horizontal = -100;
        }

        float xNorm;
        float yNorm;
        float leftPower;
        float rightPower;
        if (horizontal != 0)
          xNorm = horizontal / 900.0 + 8.0/9.0;
        else
          xNorm = 0.0;
        if (vertical != 0)
          yNorm = vertical / 900.0 + 8.0/9.0;
        else
          yNorm = 0.0;

        if (yNorm > 0)
        {
            leftPower = yNorm + xNorm;
            rightPower = yNorm - xNorm;
        }
        else
        {
            leftPower = yNorm - xNorm;
            rightPower = yNorm + xNorm;
        }

        if (leftPower > 1.0) leftPower = 1.0;
        if (leftPower < -1.0) leftPower = -1.0;

        if (rightPower > 1.0) rightPower = 1.0;
        if (rightPower < -1.0) rightPower = -1.0;

        int leftPWM = int(abs(leftPower) * joystick_resolution);
        int rightPWM = int(abs(rightPower) * joystick_resolution);

        if (leftPower > 0)
        {
            ledcWriteChannel(0, leftPWM);
            ledcWriteChannel(1, 0);
        }
        else if (leftPower < 0)
        {
            ledcWriteChannel(0, 0);
            ledcWriteChannel(1, leftPWM);
        }
        else
        {
            ledcWriteChannel(0, 0);
            ledcWriteChannel(1, 0);
        }

        if (rightPower > 0)
        {
            ledcWriteChannel(2, rightPWM);
            ledcWriteChannel(3, 0);
        }
        else if (rightPower < 0)
        {
            ledcWriteChannel(2, 0);
            ledcWriteChannel(3, rightPWM);
        }
        else
        {
            ledcWriteChannel(2, 0);
            ledcWriteChannel(3, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}


/* Setup */
void setup()
{
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();

    pinMode(4, OUTPUT);

    ledcAttachChannel(12, freq, 8, 0);
    ledcAttachChannel(2, freq, 8, 1);
    ledcAttachChannel(3, freq, 8, 2);
    ledcAttachChannel(13, freq, 8, 3);

    const char* ap_ssid = "Siege Drone";
    const char* ap_password = "EnggWarrior";

    IPAddress local_IP(192,168,4,1);
    IPAddress gateway(192,168,4,1);
    IPAddress subnet(255,255,255,0);

    WiFi.mode(WIFI_AP);

    if (!WiFi.softAPConfig(local_IP, gateway, subnet))
    {
        Serial.println("AP Config Failed");
    }

    WiFi.softAP(ap_ssid, ap_password);

    Serial.println("Access Point Started");
    Serial.print("SSID: ");
    Serial.println(ap_ssid);

    startWebServer();

    Serial.print("UI Server running at: http://");
    Serial.print(WiFi.softAPIP());
    Serial.println(":8080/");

    xTaskCreatePinnedToCore(MotorTask,"MotorTask",4096,NULL,1,NULL,1);
    xTaskCreatePinnedToCore(LedTask,"LedTask",1024,NULL,2,NULL,1);
    xTaskCreatePinnedToCore(CameraTask,"CameraTask",8192,NULL,1,NULL,0);
}


void loop()
{
}