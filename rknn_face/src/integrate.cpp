#include "integrate.h"

#include <curl/curl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>

#include "file_utils.h"
#include "image_utils.h"
#include "logger.h"

#define TAG "ingtegration"

#define SETTING_FILE "/userdata/settings.json"
#define SNAPSHOT_PATH "/userdata/snapshot/"

using json = nlohmann::json;

static std::string timezoneStr = "Asia/Ho_Chi_Minh";
static std::string deviceId = "10000000f535602a";

static void (*dataCb)(void *, void *, int, int, int, int, float, employee_data, bool);
static void (*syncCb)();

static std::map<http_method, const char *> http_method_to_string{
    {GET, "GET"},
    {POST, "POST"}};

std::string currentDateTime() {
    char buffer[20];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);

    return std::string(buffer);
}

bool create_default_json(const std::string &filename) {
    nlohmann::json json_obj;
    nlohmann::json odoo_server;

    json_obj["last_synced_timestamp"] = currentDateTime();
    odoo_server["host"] = "https://your-odoo-server.com";
    odoo_server["api_key"] = "your-api-key";
    odoo_server["check_update_interval"] = 60;
    odoo_server["device_type"] = "box_io";

    json_obj["odoo_server"] = odoo_server;

    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to create file: " << filename << std::endl;
        return false;
    }

    file << json_obj.dump(4);
    file.close();
    return true;
}

bool load_json(const std::string &filename, json &json_obj) {
    if (access(filename.c_str(), R_OK) != 0) {
        std::cout << "File not found. Creating default settings.json." << std::endl;
        if (!create_default_json(filename)) {
            return false;
        }
    }

    try {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << filename << std::endl;
            return false;
        }
        file >> json_obj;
    } catch (const std::exception &e) {
        std::cerr << "Failed to parse JSON: " << e.what() << std::endl;
        return false;
    }
    return true;
}

bool save_json(const std::string &filename, const json &json_obj) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file for writing: " << filename << std::endl;
        return false;
    }

    file << json_obj.dump(4);
    file.close();
    return true;
}

bool update_setting(const char *key, const char *new_value) {
    json json_obj;
    if (!load_json(SETTING_FILE, json_obj)) {
        return false;
    }
    if (json_obj.find(key) != json_obj.end()) {
        json_obj[key] = new_value;
    }

    bool ret = save_json(SETTING_FILE, json_obj);
    if (!ret) {
        return false;
    }
    return true;
}

std::vector<unsigned char> base64_decode(const char *encoded) {
    const std::string base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<unsigned char> decoded;
    int val = 0, valb = -8;

    while (*encoded) {
        if (*encoded == '=')
            break;
        size_t pos = base64_chars.find(*encoded);
        if (pos == std::string::npos) {
            ++encoded;
            continue;
        }

        val = (val << 6) + pos;
        valb += 6;

        if (valb >= 0) {
            decoded.push_back((val >> valb) & 0xFF);
            valb -= 8;
        }
        ++encoded;
    }

    return decoded;
}

const char *detect_image_format(const std::vector<unsigned char> &data) {
    if (data.size() >= 8) {
        // PNG: 89 50 4E 47 0D 0A 1A 0A
        if (data[0] == 0x89 && data[1] == 0x50 && data[2] == 0x4E && data[3] == 0x47 &&
            data[4] == 0x0D && data[5] == 0x0A && data[6] == 0x1A && data[7] == 0x0A) {
            return "png";
        }
    }
    if (data.size() >= 3) {
        // JPEG: FF D8 FF
        if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) {
            return "jpg";
        }
    }
    return "unknown";
}

bool save_to_file(const std::vector<unsigned char> &data, const std::string &filename) {
    std::ofstream out(filename, std::ios::binary);
    if (!out) {
        LOG_ERROR(TAG, "Failed to open file: %s", filename.c_str());
        return false;
    }

    out.write((const char *)data.data(), data.size());
    bool success = out.good();
    out.close();
    return success;
}

static int saveImage(const char *fullName, const char *email, int id, const char *data) {
    employee_data employee;
    char output_filename[128];
    employee.name = std::string(fullName);
    employee.email = std::string(email);
    employee.id = id;

    std::vector<unsigned char> image_data = base64_decode(data);
    if (image_data.empty()) {
        LOG_ERROR(TAG, "Failed to decode Base64 string");
        return -1;
    }
    const char *image_type = detect_image_format(image_data);
    if (strcmp(image_type, "unknown") == 0) {
        LOG_ERROR(TAG, "Unknown image type detected");
        return -1;
    }

    if (access(SNAPSHOT_PATH, R_OK) != 0) {
        if (mkdir(SNAPSHOT_PATH, 0777) != 0) {
            if (errno != EEXIST) {
                LOG_ERROR(TAG, "Failed to create output dir");
                return -1;
            }
        }
    }

    snprintf(output_filename, sizeof(output_filename), "%s%d.jpg", SNAPSHOT_PATH, id);

    if (strcmp(image_type, "png") == 0) {
        image_buffer_t src, dst;
        memset(&src, 0, sizeof(image_buffer_t));
        memset(&dst, 0, sizeof(image_buffer_t));
        src.virt_addr = image_data.data();
        src.size = image_data.size();
        src.format = IMAGE_FORMAT_RGBA8888;
        if (convert_rgba8888_to_rba888(&src, &dst) < 0) {
            LOG_ERROR(TAG, "Convert RGBA8888 to RGB888 fail");
            return -1;
        }
        if (write_image(output_filename, &dst) < 0) {
            LOG_ERROR(TAG, "write jpg file fail");
            free(dst.virt_addr);
            return -1;
        }
        free(dst.virt_addr);
    } else {
        if (!save_to_file(image_data, std::string(output_filename))) {
            LOG_ERROR("SAVE", "Failed to create output file");
            return -1;
        }
    }

    image_buffer_t src_image;
    image_buffer_t img;
    letterbox_t letter_box;
    memset(&img, 0, sizeof(image_buffer_t));
    memset(&src_image, 0, sizeof(image_buffer_t));
    memset(&letter_box, 0, sizeof(letterbox_t));
    int bg_color = 114;
    int ret = read_image(output_filename, &src_image);
    if (ret != 0) {
        LOG_ERROR(TAG, "read image fail! ret=%d image_path=%s", ret, output_filename);
        goto remove_file;
    }

    img.width = 320;
    img.height = 320;
    img.format = IMAGE_FORMAT_RGB888;
    img.size = get_image_size(&img);
    img.virt_addr = (unsigned char *)malloc(img.size);
    ret = convert_image_with_letterbox(&src_image, &img, &letter_box, bg_color);
    if (ret < 0) {
        LOG_ERROR(TAG, "convert_image fail! ret=%d", ret);
        goto remove_file;
    }

    if (dataCb != NULL) {
        dataCb((void *)src_image.virt_addr, (void *)img.virt_addr,
               src_image.width, src_image.height,
               letter_box.x_pad, letter_box.y_pad,
               letter_box.scale, employee, true);
    }
    if (src_image.virt_addr) {
        free(src_image.virt_addr);
    }
    if (img.virt_addr) {
        free(img.virt_addr);
    }

    return 0;

remove_file:
    if (src_image.virt_addr) {
        free(src_image.virt_addr);
    }
    if (img.virt_addr) {
        free(img.virt_addr);
    }
    remove(output_filename);
    return -1;
}

int deleteFile(int id) {
    char snapshotFile[256];
    snprintf(snapshotFile, sizeof(snapshotFile), "%s%d.jpg", SNAPSHOT_PATH, id);
    if (access(snapshotFile, F_OK) == 0) {
        if (remove(snapshotFile) == 0) {
            return 0;
        }
    }
    return -1;
}

static size_t writeConfigToString(void *ptr, size_t size, size_t count, void *stream) {
    ((std::string *)stream)->append((char *)ptr, 0, size * count);
    return size * count;
}

int Integrate::request(std::string url, http_method method,
                       std::string apiKey, std::string payload, std::string *response,
                       long timeout = 5000) {
    int ret = 0;
    CURL *curl;
    CURLcode res;
    std::string apiKeyHeader = "api-key: " + apiKey;
    curl = curl_easy_init();
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        // Set the headers
        struct curl_slist *headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, apiKeyHeader.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE_LARGE, payload.length());
        curl_easy_setopt(curl, CURLOPT_COPYPOSTFIELDS, payload.c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, http_method_to_string.at(method));
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeConfigToString);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeout);
        res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            LOG_ERROR(TAG, "curl_easy_perform() failed: %s", curl_easy_strerror(res));
            ret = -1;
        }
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        return ret;
    }
    return -1;
}

void Integrate::getEmployee() {
    std::string url = odooHost + std::string("/api/device/sync_employee");
    std::string perPage = "2";  // Example items per page
    int current_page = 1;
    int last_page = 1;

    do {
        std::string responseString;
        std::string page = std::to_string(current_page);
        std::string jsonBody = "{\"last_synced_timestamp\":\"" + lastSyncTime +
                               "\", \"timezone\": \"" + timezoneStr +
                               "\", \"page\": " + page +
                               ", \"per_page\":" + perPage +
                               ", \"device_id\": \"" + deviceId +
                               "\"}";

        int ret = request(url, GET, odooApiKey, jsonBody, &responseString, 20000);
        if (ret < 0) {
            LOG_ERROR(TAG, "Curl failed for page %d\n", current_page);
            return;
        }

        try {
            json jobj = json::parse(responseString);
            if (jobj.find("current_page") != jobj.end() && jobj.find("last_page") != jobj.end()) {
                current_page = jobj["current_page"].get<int>();
                last_page = jobj["last_page"].get<int>();
            } else {
                LOG_ERROR(TAG, "Pagination info missing for page %d\n", current_page);
                return;
            }

            if (jobj.find("employees") != jobj.end()) {
                auto j_data = jobj["employees"];
                int num = j_data.size();
                for (int i = 0; i < num; i++) {
                    auto j_obj = j_data[i];
                    employee_data data;
                    int employee_id = -1;
                    bool active = false;
                    std::string email = "";
                    std::string fullName = "";
                    std::string faceimage = "";

                    if ((j_obj.find("employee_id") != j_obj.end()) && !j_obj["employee_id"].is_null() &&
                        j_obj["employee_id"].is_number_integer()) {
                        employee_id = j_obj["employee_id"].get<int>();
                    }
                    if ((j_obj.find("active") != j_obj.end()) && !j_obj["active"].is_null() && j_obj["active"].is_boolean()) {
                        active = j_obj["active"].get<bool>();
                    }
                    if ((j_obj.find("email") != j_obj.end()) && !j_obj["email"].is_null() && j_obj["email"].is_string()) {
                        email = j_obj["email"].get<std::string>();
                    }
                    if ((j_obj.find("fullname") != j_obj.end()) && !j_obj["fullname"].is_null() && j_obj["fullname"].is_string()) {
                        fullName = j_obj["fullname"].get<std::string>();
                    }
                    if ((j_obj.find("faceimage") != j_obj.end()) && !j_obj["faceimage"].is_null() && j_obj["faceimage"].is_string()) {
                        faceimage = j_obj["faceimage"].get<std::string>();
                    }

                    data.email = email;
                    data.name = fullName;
                    data.id = employee_id;

                    if (dataCb != NULL) {
                        dataCb(NULL, NULL, 0, 0, 0, 0, 0, data, false);
                    }
                    deleteFile(employee_id);

                    if (active && !faceimage.empty()) {
                        if (saveImage(fullName.c_str(), email.c_str(), employee_id, faceimage.c_str()) < 0) {
                            LOG_ERROR(TAG, "Save image failed");
                            continue;
                        }
                    }
                }
            } else {
                LOG_WARNING(TAG, "No employees data in page %d", current_page);
            }
        } catch (const std::exception &e) {
            LOG_ERROR(TAG, "Failed to parse JSON for page %d: %s", current_page, e.what());
        }
        current_page++;
    } while (current_page <= last_page);

    if (syncCb != NULL) {
        syncCb();
    }
}

void Integrate::getUpdate() {
    std::string responseString;
    std::string url = odooHost + std::string("/api/device/check_sync");

    std::string jsonBody = "{\"last_synced_timestamp\":\"" + lastSyncTime +
                           "\", \"timezone\": \"" + timezoneStr +
                           "\", \"device_id\": \"" + deviceId +
                           "\"}";
    do {
        int ret = request(url, GET, odooApiKey, jsonBody, &responseString);
        if (ret < 0) {
            LOG_ERROR(TAG, "Request %s fail!", url.c_str());
            break;
        }

        try {
            json jobj = json::parse(responseString);

            if (jobj.find("status") != jobj.end()) {
                int status = jobj["status"].get<int>();
                if (status == 200) {
                    std::string updateEmployee = jobj.find("employee") != jobj.end() ? jobj["employee"].get<std::string>() : "";
                    if (updateEmployee == "1") {
                        getEmployee();
                        std::string time = currentDateTime();
                        if (update_setting("last_synced_timestamp", time.c_str())) {
                            lastSyncTime = time;
                        }
                    }
                } else {
                    LOG_WARNING(TAG, "RES: %s", responseString.c_str());
                }
            }
        } catch (const std::exception &e) {
            LOG_ERROR(TAG, "Failed to parse JSON response: %s", e.what());
        }
    } while (0);
    sleep(checkSyncInterval);
}

int Integrate::postAttendance(employee_data data) {
    std::string responseString;
    std::string url = odooHost + std::string("/api/employee/attendances");
    std::string jsonBody = "{\"email\":\"" + data.email +
                           "\", \"timestamp\": \"" + data.time +
                           "\", \"device_type\": \"" + deviceType +
                           "\", \"faceimage\": \"" + "" +
                           "\", \"timezone\": \"" + timezoneStr +
                           "\", \"device_id\": \"" + deviceId +
                           "\"}";

    int ret = request(url, POST, odooApiKey, jsonBody, &responseString);
    if (ret < 0) {
        LOG_ERROR(TAG, "Request %s fail!", url.c_str());
        return -1;
    }

    try {
        json jobj = json::parse(responseString);
        if (jobj.find("status") != jobj.end()) {
            int status = jobj["status"].get<int>();
            if (status == 200) {
                ret = 0;
            } else {
                LOG_WARNING(TAG, "RES: %s", responseString.c_str());
                ret = -1;
            }
        } else {
            ret = -1;
        }
    } catch (const std::exception &e) {
        LOG_ERROR(TAG, "Failed to parse JSON response: %s", e.what());
        ret = -1;
    }
    return ret;
}

void Integrate::registerDataCb(void (*cb)(void *, void *, int, int, int, int, float, employee_data, bool)) {
    dataCb = cb;
}

void Integrate::registerSyncCb(void (*cb)()) {
    syncCb = cb;
}

void Integrate::loadSetting() {
    json j_obj;
    odooHost = "";
    odooApiKey = "";
    deviceType = "box_io";
    checkSyncInterval = 60;  // 60 second
    lastSyncTime = currentDateTime();

    if (!load_json(SETTING_FILE, j_obj)) {
        return;
    }
    if ((j_obj.find("last_synced_timestamp") != j_obj.end()) && !j_obj["last_synced_timestamp"].is_null() && j_obj["last_synced_timestamp"].is_string()) {
        lastSyncTime = j_obj["last_synced_timestamp"].get<std::string>();
    }
    if ((j_obj.find("odoo_server") != j_obj.end()) && !j_obj["odoo_server"].is_null()) {
        auto odoo_server = j_obj["odoo_server"];
        if ((odoo_server.find("host") != odoo_server.end()) && !odoo_server["host"].is_null() && odoo_server["host"].is_string()) {
            odooHost = odoo_server["host"].get<std::string>();
        }
        if ((odoo_server.find("api_key") != odoo_server.end()) && !odoo_server["api_key"].is_null() && odoo_server["api_key"].is_string()) {
            odooApiKey = odoo_server["api_key"].get<std::string>();
        }
        if ((odoo_server.find("device_type") != odoo_server.end()) && !odoo_server["device_type"].is_null() && odoo_server["device_type"].is_string()) {
            deviceType = odoo_server["device_type"].get<std::string>();
        }
        if ((odoo_server.find("check_update_interval") != odoo_server.end()) && !odoo_server["check_update_interval"].is_null() &&
            odoo_server["check_update_interval"].is_number_integer()) {
            checkSyncInterval = odoo_server["check_update_interval"].get<int>();
        }
    }
}

Integrate::Integrate() {
    Logger *logger = get_logger();
    logger_enable_tag(logger, TAG);
    loadSetting();
}

Integrate::~Integrate() {
}
