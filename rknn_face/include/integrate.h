#ifndef INTEGRATE_H
#define INTEGRATE_H
#include <map>
#include <string>
#include <vector>

#include "employee_interface.h"

typedef enum {
    GET = 0,
    POST
} http_method;

class Integrate {
   private:
    std::string lastSyncTime;
    std::string odooHost;
    std::string odooApiKey;
    std::string deviceType;
    int checkSyncInterval;

   private:
    int request(std::string url, http_method method, std::string apiKey, std::string payload, std::string *response, long timeout);
    void loadSetting();

   public:
    Integrate(/* args */);
    ~Integrate();
    void getEmployee();
    void getUpdate();
    int postAttendance(employee_data data);
    void registerDataCb(void (*cb)(void *, void *, int, int, int, int, float, employee_data, bool));
    void registerSyncCb(void (*cb)());
};

#endif
