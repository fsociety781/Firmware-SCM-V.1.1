#include "provisioning.h"

WebServer* Provisioning::_server = nullptr;
LedTask* Provisioning::_staticLedTask = nullptr;

// HTML page for provisioning (from your design)
const char PAGE_PROVISION[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <title>Upload your files</title>
  <style>
    body { background: #f6f8fc; font-family: 'Segoe UI', sans-serif; margin: 0; }
    .upload-container {
      width: 370px;
      margin: 60px auto;
      background: #fff;
      border-radius: 28px;
      box-shadow: 0 8px 32px rgba(60,95,233,0.09);
      padding: 45px 30px 40px 30px;
      position: relative;
    }
    .upload-title { text-align: center; font-size: 1.4rem; font-weight: 600; margin-bottom: 10px; color: #21223e; }
    .upload-desc { text-align: center; font-size: 0.98rem; color: #a0a5be; margin-bottom: 22px; }
    .drop-zone {
      border: 2px dashed #c6d3ee;
      border-radius: 14px;
      padding: 40px 10px;
      display: flex;
      flex-direction: column;
      align-items: center;
      background: #f6f8fc;
      transition: border-color 0.3s;
      cursor: pointer;
      min-height: 120px;
      margin-bottom: 16px;
    }
    .drop-zone.dragover { border-color: #3c5fe9; }
    .folder-icon { font-size: 48px; color: #3c5fe9; margin-bottom: 13px; }
    .drop-zone-text { color: #a0a5be; font-size: 1rem; font-weight: 500; }
    .upload-btn {
      display: block;
      margin: 20px auto 0 auto;
      padding: 10px 36px;
      font-size: 1rem;
      border-radius: 7px;
      border: none;
      background: #3c5fe9;
      color: #fff;
      font-weight: 600;
      box-shadow: 0 2px 8px rgba(60,95,233,0.11);
      cursor: pointer;
      transition: background 0.2s;
    }
    .upload-btn:disabled {
      background: #b2b7c5;
      cursor: not-allowed;
    }
    .error-message {
      color: #e03c4a;
      font-size: 0.98rem;
      text-align: center;
      margin-top: 10px;
      display: none;
    }
    @media (max-width: 480px) {
      .upload-container { width: 98vw; padding: 20px 2vw; }
    }
  </style>
  <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.2/css/all.min.css">
</head>
<body>
  <div class="upload-container">
    <div class="upload-title">Upload your files</div>
    <div class="upload-desc">File should be JSON (Identity)</div>
    <form id="uploadForm" method="POST" action="/upload" enctype="multipart/form-data" autocomplete="off">
      <label class="drop-zone" id="dropZone">
        <span class="folder-icon"><i class="fas fa-folder"></i></span>
        <span class="drop-zone-text" id="dropZoneText">Drag & Drop your file here.</span>
        <input type="file" id="fileInput" name="identity" accept=".json" style="display:none;" />
      </label>
      <button class="upload-btn" id="uploadBtn" type="submit" disabled>Upload</button>
      <div class="error-message" id="errorMsg">File must be a .json file!</div>
    </form>
  </div>
  <script>
    const dropZone = document.getElementById('dropZone');
    const fileInput = document.getElementById('fileInput');
    const dropZoneText = document.getElementById('dropZoneText');
    const uploadBtn = document.getElementById('uploadBtn');
    const errorMsg = document.getElementById('errorMsg');
    let fileReady = false;

    function checkFile(file) {
      if (file && file.name.toLowerCase().endsWith('.json')) {
        errorMsg.style.display = "none";
        dropZoneText.textContent = file.name;
        uploadBtn.disabled = false;
        fileReady = true;
        return true;
      } else {
        errorMsg.style.display = "block";
        dropZoneText.textContent = "Drag & Drop your file here.";
        uploadBtn.disabled = true;
        fileReady = false;
        return false;
      }
    }

    dropZone.addEventListener('click', () => fileInput.click());
    dropZone.addEventListener('dragover', (e) => {
      e.preventDefault(); dropZone.classList.add('dragover');
    });
    dropZone.addEventListener('dragleave', (e) => {
      dropZone.classList.remove('dragover');
    });
    dropZone.addEventListener('drop', (e) => {
      e.preventDefault();
      dropZone.classList.remove('dragover');
      if (e.dataTransfer.files.length) {
        fileInput.files = e.dataTransfer.files;
        checkFile(e.dataTransfer.files[0]);
      }
    });
    fileInput.addEventListener('change', (e) => {
      if (fileInput.files.length) {
        checkFile(fileInput.files[0]);
      } else {
        dropZoneText.textContent = "Drag & Drop your file here.";
        uploadBtn.disabled = true;
        fileReady = false;
      }
    });
    document.getElementById('uploadForm').addEventListener('submit', function(e){
      if (!fileReady) {
        e.preventDefault();
        errorMsg.style.display = "block";
      }
    });
  </script>
</body>
</html>
)rawliteral";

Provisioning::Provisioning(const char* ap_ssid, const char* ap_pass, LedTask &ledTask, const char* file_path)
    : _ap_ssid(ap_ssid), _ap_pass(ap_pass), _file_path(file_path), _ledTask(ledTask)
{
    _staticLedTask = &_ledTask;
}

void Provisioning::begin() {
    if (!LittleFS.begin()) {
        Serial.println("LittleFS mount failed!");
        return;
    }
    if (!isProvisioned()) {
        startAPMode();
    }
}

bool Provisioning::isProvisioned() {
    return LittleFS.exists(_file_path.c_str());
}

String Provisioning::getIdentity() {
    File file = LittleFS.open(_file_path.c_str(), "r");
    if (!file) return "";
    String data = file.readString();
    file.close();
    return data;
}

void Provisioning::startAPMode() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(_ap_ssid.c_str(), _ap_pass.c_str());
    if (_staticLedTask) _staticLedTask->setProvisioningNeeded();
    Serial.print("AP Mode. Connect to: ");
    Serial.println(_ap_ssid);
    Serial.println("Open: http://192.168.4.1/ on your browser");
    setupWebServer();
    while (!isProvisioned()) {
        _server->handleClient();
        delay(10);
    }
    Serial.println("Provisioned! Restarting...");
    delay(2000);
    if (_staticLedTask) _staticLedTask->setProvisioningSuccess();
    delay(2000);
    ESP.restart();
}

void Provisioning::setupWebServer() {
    _server = new WebServer(80);

    _server->on("/", HTTP_GET, handleRoot);
    _server->on("/upload", HTTP_POST, []() {
        _server->send(200, "text/html", "<h2>Upload Failed</h2>");
    }, handleUpload);
    _server->on("/success", HTTP_GET, handleSuccess);

    _server->begin();
    Serial.println("Web server started: http://192.168.4.1/");
}

void Provisioning::handleRoot() {
    _server->send(200, "text/html", PAGE_PROVISION);
}

void Provisioning::handleUpload() {
    HTTPUpload& upload = _server->upload();
    if (upload.status == UPLOAD_FILE_START) {
        File file = LittleFS.open("/device_info.json", "w");
        file.close();
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        File file = LittleFS.open("/device_info.json", "a");
        if (file) file.write(upload.buf, upload.currentSize);
        file.close();
    } else if (upload.status == UPLOAD_FILE_END) {
        _server->sendHeader("Location", "/success");
        _server->send(303);
    }
}

void Provisioning::handleSuccess() {
    String page = "<h2>Provisioning Sukses!</h2><p>Device akan restart otomatis.</p>";
    _server->send(200, "text/html", page);
}
