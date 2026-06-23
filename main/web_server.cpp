#include "web_server.h"
#include <esp_https_server.h>
#include <esp_log.h>
#include "esp_codec_dev.h"

extern esp_codec_dev_handle_t output_dev;

static const char *TAG = "WEB_SERVER";
static httpd_handle_t server_handle = NULL;
static int ws_fd = -1;

extern QueueHandle_t audio_tx_queue;

const char* cacert_pem = R"=====(-----BEGIN CERTIFICATE-----
MIIDwTCCAqmgAwIBAgIUW6VGTGh0A7RB7nTI9kQBGx8nZycwDQYJKoZIhvcNAQEL
BQAwcDELMAkGA1UEBhMCVVMxDjAMBgNVBAgMBVN0YXRlMQ0wCwYDVQQHDARDaXR5
MRUwEwYDVQQKDAxPcmdhbml6YXRpb24xEzARBgNVBAsMCkRlcGFydG1lbnQxFjAU
BgNVBAMMDTE5Mi4xNjguMC4xMDkwHhcNMjYwNjIzMTEyNzE3WhcNMzYwNjIwMTEy
NzE3WjBwMQswCQYDVQQGEwJVUzEOMAwGA1UECAwFU3RhdGUxDTALBgNVBAcMBENp
dHkxFTATBgNVBAoMDE9yZ2FuaXphdGlvbjETMBEGA1UECwwKRGVwYXJ0bWVudDEW
MBQGA1UEAwwNMTkyLjE2OC4wLjEwOTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCC
AQoCggEBAIq768wj7jL7dB3ByTwzo2NzgINnrUcuLOTbt+xfYX6Bz95a+KnOc8ov
4/iQxRepJwf2LQY6LWYzMrL0XnHJfXddXjOJULwDsL2t/y9l5b5jINiuNrmF+bf3
R0IGFK+/MWNaE5UBbM4OqM94B6wfQ3gpUKm6zoNRFG1/p6ALufKqN9gC1Xmc3Od6
C2vDrkR1q91OWlMPoXI9r/TV/DGJQk/bDX0YPiyCi1Ixye4n9e74K08kqQcN+WrP
bGXIVsnFAnk2aCtZjHb4CK7NIk5IHYqkc075SJlFRFaXO+VJnELasYZ9Cf//72he
qSj/wE1KKw6/Pimqza2uig+7BI8Jh/sCAwEAAaNTMFEwHQYDVR0OBBYEFMgfEgSB
ic0ASdu7m1jDS9IbnlbyMB8GA1UdIwQYMBaAFMgfEgSBic0ASdu7m1jDS9Ibnlby
MA8GA1UdEwEB/wQFMAMBAf8wDQYJKoZIhvcNAQELBQADggEBAEj/6rClXYHPnWjT
WbGHUt7W15iQr6BwQoWs05xIInuH9tp3LIfJ+Zlv4oCWZJRhkdmTF7f95GDRDCwB
DJC7Piv+4TdvTERL5naVqRky3ugLaXEAjjzHgNUQ5kZ4xdZWQBhMif9jlUofAckv
LZKw05yqbY7UHlWeje7Ooynwsvi/mD6HfxH28K/s9O+mHB9M8GvpLoaxYrQMRWww
27/kYm0t5WQ80SAEEcqwWyK/cwHKTAhcC3MnuhxcECXaHWH8FkbUiv0/w16TfU6x
zf1rWTTfeNgJdUXKZ4GQBww0Ac3KLrOD5jSP3wmZtoR2YX4pMSgBGJVFv9g3lfQn
MRI40dU=
-----END CERTIFICATE-----
)=====";

const char* prvtkey_pem = R"=====(-----BEGIN PRIVATE KEY-----
MIIEvQIBADANBgkqhkiG9w0BAQEFAASCBKcwggSjAgEAAoIBAQCKu+vMI+4y+3Qd
wck8M6Njc4CDZ61HLizk27fsX2F+gc/eWvipznPKL+P4kMUXqScH9i0GOi1mMzKy
9F5xyX13XV4ziVC8A7C9rf8vZeW+YyDYrja5hfm390dCBhSvvzFjWhOVAWzODqjP
eAesH0N4KVCpus6DURRtf6egC7nyqjfYAtV5nNznegtrw65EdavdTlpTD6FyPa/0
1fwxiUJP2w19GD4sgotSMcnuJ/Xu+CtPJKkHDflqz2xlyFbJxQJ5NmgrWYx2+Aiu
zSJOSB2KpHNO+UiZRURWlzvlSZxC2rGGfQn//+9oXqko/8BNSisOvz4pqs2trooP
uwSPCYf7AgMBAAECggEABySIuIXAYvXo8wqXSpcFWlPyhxFvQu3A2ExAVRZOEIjX
bm/JmK3X7qN2PcXFAqRYrZjCQFf+Hre+bFHs4OKKUqXHI/51s9BkKPKMjmCqf5mz
8blPzk/Jsmven9VspZBsQbIRYF0RQISnB/4lNaVAay8usiZmMS2bUHiU5UZlSEs2
1SAsENZPlu3mNUJD5Lw47gCsabTIrWW22bBtLFZ6kAPjyeHvzpQquWFePBy1+JZo
o7eCjlc5QhliEETfdtzzOFIdgSFLw487KwokBUonIHUtb2lTSUUxxg8CkyXCGRxQ
IMr5ULI0/XLiUlIXTIk+PeH6pD51UIsf2PSfWmJNRQKBgQC+GkRb9odUz8u3HsG6
fPfSF7akHMkhn2p4GK3XeoqB13PS4B4phupmZu2kxrbNz/mNGC6kt6HYRdjZxyKn
kcV8znQjG0w0UZjvXkQO7+GUV1e8Ej7he5V+ARj+9X9J6Boc0j3qj2hWMKfCrSh/
/7IajcETXqRw0uIsk0Der7F2HwKBgQC60zPRvHbalWMBMqhC/PV8bxeiz5hL8Ilg
mOBklyfoE0I7TPeGTMB4w9to4flWjnhiv3dUh4hiPf1gR9snz02f5c+zEa+Tic/W
g+oSVk6hYc9/3sfUXMMHpufw4IpU3kFg3SIRnlPro6MkDMKhbt9pjcKh16ZU1mpC
mMD81q7apQKBgA2rBc824nQOnK8F3xfxdD/+xHr4Nt3cAGOyIo2jmeHMA9/djU2f
DatfKyb1wp75nQ+v9WqSaWiLXRQLZUp3CKP4lBESHWCFnWFYfbw1MxrfTMeQ6ER+
BjmRCqMKM6S0s2vvEdSTiwTnaqhsmsTZNY0DNCaYX2pdPzXFQJzCNRgxAoGBAJ6g
RwZU6+GKJ6bTuTQvjcwak0oE033e/PXMt/IQuax99aVeI2ifcGjZe0khXVCV5TeK
9CoMbctkcOc3+6dgh7s1KFYVtSsjPxoXpT3ulBLIdqNOqALyxBGSMKtAK5QFpiM1
fwDQmtafeRxZzUO+XOlFmTVLYgn0iAKFqo7DRXGVAoGAEnvlcgM9yWrMKX9FKdJu
x1cGh5VfU9KYxYlAB135o5IfNpZHFO/tr3j+0NQv0OUoDVdyd0mRejMNHrpdIrbS
KkXRfZ0gMUSdv6A31+pdZL0fyppgJUBe00OOfw8sVPiluaxhZHrHH7UBWhmasmbB
Qi2lNkrQI4xqKgRCiM6o48I=
-----END PRIVATE KEY-----
)=====";

const char* index_html = R"=====(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 Mobile Intercom</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background: #121212; color: #fff; text-align: center; margin: 0; padding: 20px; }
    h1 { color: #bb86fc; }
    button { background: #03dac6; color: #000; border: none; padding: 20px 40px; font-size: 24px; border-radius: 12px; cursor: pointer; font-weight: bold; margin-top: 50px;}
    button:hover { background: #02b3a4; }
    .btn-stop { background: #cf6679; display: none; }
    .btn-stop:hover { background: #b05263; }
  </style>
</head>
<body>
  <h1>Mobile Intercom</h1>
  <button id="btn-start" onclick="startCall()">Start Call</button>
  <button id="btn-stop" class="btn-stop" onclick="stopCall()">End Call</button>

  <script>
    let ws;
    let audioContext;
    let mediaStream;
    let processor;
    let nextPlayTime = 0;

    async function startCall() {
        document.getElementById('btn-start').style.display = 'none';
        document.getElementById('btn-stop').style.display = 'inline-block';
        
        audioContext = new (window.AudioContext || window.webkitAudioContext)({sampleRate: 16000});
        if (audioContext.state === 'suspended') {
            await audioContext.resume();
        }
        
        ws = new WebSocket('wss://' + location.host + '/ws');
        ws.binaryType = 'arraybuffer';
        
        ws.onopen = async () => {
            console.log('Connected');
            
            // Microphone input
            try {
                mediaStream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: true, noiseSuppression: true, sampleRate: 16000 } });
                const source = audioContext.createMediaStreamSource(mediaStream);
                
                // Downsample to 1 channel 16-bit 16kHz and send via WS
                processor = audioContext.createScriptProcessor(2048, 1, 1);
                source.connect(processor);
                processor.connect(audioContext.destination);
                
                processor.onaudioprocess = function(e) {
                    if (ws.readyState === WebSocket.OPEN) {
                        const inputData = e.inputBuffer.getChannelData(0);
                        const pcmData = new Int16Array(inputData.length);
                        for (let i = 0; i < inputData.length; i++) {
                            let s = Math.max(-1, Math.min(1, inputData[i]));
                            pcmData[i] = s < 0 ? s * 0x8000 : s * 0x7FFF;
                        }
                        ws.send(pcmData.buffer);
                    }
                };
            } catch (err) {
                console.error("Mic error", err);
            }
        };
        
        ws.onmessage = (event) => {
            if (event.data instanceof ArrayBuffer) {
                const pcm16 = new Int16Array(event.data);
                const float32 = new Float32Array(pcm16.length);
                for(let i=0; i<pcm16.length; i++) {
                    float32[i] = pcm16[i] / 32768.0;
                }
                const buffer = audioContext.createBuffer(1, float32.length, 16000);
                buffer.copyToChannel(float32, 0);
                
                const source = audioContext.createBufferSource();
                source.buffer = buffer;
                source.connect(audioContext.destination);
                
                if (nextPlayTime < audioContext.currentTime) {
                    nextPlayTime = audioContext.currentTime + 0.05;
                } else if (nextPlayTime > audioContext.currentTime + 0.5) {
                    // Snap back to real-time to avoid huge latency buildup!
                    nextPlayTime = audioContext.currentTime + 0.05;
                }
                source.start(nextPlayTime);
                nextPlayTime += buffer.duration;
            }
        };
        
        ws.onclose = () => stopCall();
    }

    function stopCall() {
        if(ws) ws.close();
        if(processor) processor.disconnect();
        if(mediaStream) mediaStream.getTracks().forEach(t => t.stop());
        document.getElementById('btn-start').style.display = 'inline-block';
        document.getElementById('btn-stop').style.display = 'none';
    }
  </script>
</body>
</html>
)=====";

static esp_err_t index_html_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, index_html, strlen(index_html));
}

static esp_err_t ws_handler(httpd_req_t *req) {
    if (req->method == HTTP_GET) {
        ESP_LOGI(TAG, "Handshake done, the new connection was opened");
        ws_fd = httpd_req_to_sockfd(req);
        esp_codec_dev_set_out_vol(output_dev, 70.0);
        return ESP_OK;
    }
    
    httpd_ws_frame_t ws_pkt;
    uint8_t *buf = NULL;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.type = HTTPD_WS_TYPE_BINARY;
    
    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "httpd_ws_recv_frame failed to get frame len with %d", ret);
        return ret;
    }
    
    if (ws_pkt.len > 0) {
        buf = (uint8_t*)calloc(1, ws_pkt.len + 1);
        if (buf == NULL) {
            ESP_LOGE(TAG, "Failed to calloc memory for buf");
            return ESP_ERR_NO_MEM;
        }
        ws_pkt.payload = buf;
        ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
        if (ret == ESP_OK) {
            esp_codec_dev_write(output_dev, buf, ws_pkt.len);
        } else {
            ESP_LOGE(TAG, "httpd_ws_recv_frame failed with %d", ret);
        }
        free(buf);
    }
    
    // Now, synchronously push pending microphone audio back to the mobile phone!
    if (audio_tx_queue) {
        uint8_t tx_buf[1024];
        int chunks_sent = 0;
        // Non-blocking drain of the queue
        while (xQueueReceive(audio_tx_queue, tx_buf, 0) == pdTRUE) {
            httpd_ws_frame_t tx_pkt;
            memset(&tx_pkt, 0, sizeof(httpd_ws_frame_t));
            tx_pkt.payload = tx_buf;
            tx_pkt.len = 1024;
            tx_pkt.type = HTTPD_WS_TYPE_BINARY;
            
            // Synchronous send directly from the active HTTP task
            httpd_ws_send_frame(req, &tx_pkt);
            
            chunks_sent++;
            // Don't starve the receiver if there's a huge backlog
            if (chunks_sent >= 4) break; 
        }
    }
    
    return ret;
}

void start_webserver(void) {
    httpd_ssl_config_t config = HTTPD_SSL_CONFIG_DEFAULT();
    config.servercert = (const uint8_t *)cacert_pem;
    config.servercert_len = strlen(cacert_pem) + 1;
    config.prvtkey_pem = (const uint8_t *)prvtkey_pem;
    config.prvtkey_len = strlen(prvtkey_pem) + 1;

    // config.httpd.max_uri_handlers = 10;
    
    if (httpd_ssl_start(&server_handle, &config) == ESP_OK) {
        httpd_uri_t uri_get = { .uri = "/", .method = HTTP_GET, .handler = index_html_handler, .user_ctx = NULL };
        httpd_register_uri_handler(server_handle, &uri_get);

        httpd_uri_t ws_uri = { .uri = "/ws", .method = HTTP_GET, .handler = ws_handler, .user_ctx = NULL, .is_websocket = true };
        httpd_register_uri_handler(server_handle, &ws_uri);
    } else {
        ESP_LOGE(TAG, "Failed to start HTTPS server");
    }
}
