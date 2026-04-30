#include <string>
#include <exception>
#include <mutex>

#include "w_log.h"
#include "httplib.h"
#include "json.hpp"

using namespace nlohmann;

#define JSON_IS_NULL(json_obj, field_name) \
    (!(json_obj).contains(field_name) || ((json_obj)[field_name].is_null()))

#define W_WAPI_HTTP_URL_BASE "http://127.0.0.1:8081"
#define W_HTTP_REQUEST_TIMEOUT_USECOND  (500000)    /* 500ms */

namespace {
class HTTPClient
{
public:
    ~HTTPClient()
    {
        if (m_pClient)
        {
            delete m_pClient;
            m_pClient = nullptr;
            //printf("delete m_pClient Success !!!\n");
        }
    }

    HTTPClient()
    {
        if (!m_pClient)
        {
            m_pClient = new _httplib::Client(W_WAPI_HTTP_URL_BASE);
            if (m_pClient)
            {
                /* 设置500毫秒超时 */
                m_pClient->set_connection_timeout(0, W_HTTP_REQUEST_TIMEOUT_USECOND);
                m_pClient->set_read_timeout(0, W_HTTP_REQUEST_TIMEOUT_USECOND);
                m_pClient->set_write_timeout(0, W_HTTP_REQUEST_TIMEOUT_USECOND);
                //printf("new _httplib::Client Success !!!\n");
            }
            else
            {
                fprintf(stderr, "new _httplib::Client Failed !!!\n");
            }
        }
    }

    /* 获取初始化状态 */
    bool isInitialized()
    {
        return m_pClient != nullptr;
    }

    /* POST */
    int post(const std::string &strPath, const std::string &strBody, const std::string &strContentType)
    {
        if (!m_pClient)
        {
            return -1;
        }

        std::lock_guard<std::mutex> lock(m_stdMutex);
        auto res = m_pClient->Post(strPath.c_str(), strBody, strContentType.c_str());
        if (res)
        {
            if (res->status == 200)
            {
                try
                {
                    json jsRes = json::parse(res->body, nullptr, false);
                    if (jsRes["errno"]  != 200000)
                    {
                        W_LOGE("POST [%s] failed, resp: %s\n", strBody.c_str(), res->body.c_str());
                    }
                    else
                    {
                        return 0;
                    }
                }
                catch(const std::exception &e)
                {
                    W_LOGE("exception: %s\n", e.what());
                }
            }
            else
            {
                W_LOGE("POST [%s] failed, resp: %s\n", strBody.c_str(), res->body.c_str());
            }
        }

        return -1;
    }

private:
    _httplib::Client *m_pClient{nullptr};
    std::mutex m_stdMutex;
};
}

/* 自动初始化HTTPClient */
static HTTPClient g_cHTTPClient;

void W_OperateLog(int s32LogFamily, int s32LogType, const char *ps8LogDetail, const char *ps8LogExtra)
{
    /* 入参检查 */
    if ((s32LogFamily <= W_LOG_FAMILY_ALL || s32LogFamily >= W_LOG_FAMILY_MAX)
        || (s32LogType <= W_LOG_TYPE_ALL || s32LogType >= W_LOG_TYPE_MAX)
        || !ps8LogDetail)
    {
        W_LOGE("Invalid input parameter\n");
        return;
    }

    if (!g_cHTTPClient.isInitialized())
    {
        W_LOGE("HTTPClient is not initialized\n");
        return;
    }

    json jsReq, jsLogExtra;
    jsReq["LogFamily"] = s32LogFamily;
    jsReq["LogType"] = s32LogType;
    jsReq["LogDetail"] = ps8LogDetail;
    jsLogExtra = json::object();

    if (ps8LogExtra)
    {
        printf("ps8LogExtra: %s\n", ps8LogExtra);
        try
        {
            json jsExtra = json::parse(ps8LogExtra, nullptr, false);
            
            /* 用户 */
            if (JSON_IS_NULL(jsExtra, "User"))
            {
                jsReq["LogSource"] = "admin";
            }
            else
            {
                jsReq["LogSource"] = jsExtra["User"];
            }

            /* 请求端IP */
            if (JSON_IS_NULL(jsExtra, "ReqIp"))
            {
                jsReq["LogReqIp"] = "127.0.0.1";
            }
            else
            {
                jsReq["LogReqIp"] = jsExtra["ReqIp"];
            }

            /* 时间戳 */
            if (JSON_IS_NULL(jsExtra, "TimeStamp"))
            {
                jsReq["LogTime"] = time(NULL);
            }
            else
            {
                jsReq["LogTime"] = jsExtra["TimeStamp"];
            }

            jsLogExtra = jsExtra;
        }
        catch(std::exception &e)
        {
            W_LOGE("LogExtra is invalid, error: %s\n", e.what());
            jsReq["LogSource"] = "admin";
            jsReq["LogReqIp"] = "127.0.0.1";
            jsReq["LogTime"] = time(NULL);
        }
    }
    else
    {
        jsReq["LogSource"] = "admin";
        jsReq["LogReqIp"] = "127.0.0.1";
        jsReq["LogTime"] = time(NULL);
    }

    jsReq["LogExtra"] = jsLogExtra;

    std::string strReqPath = "/WAPI/V1.0/System/LogInfos";
    std::string strContentType = "application/json";
    std::string strReqBody = jsReq.dump();
    printf("strReqBody: %s\n", strReqBody.c_str());

    if (0 != g_cHTTPClient.post(strReqPath, strReqBody, strContentType))
    {
        W_LOGE("Post failed\n");
    }
}

void W_ExportLog(int reqSrc, const char *pName, int logFamily, int logType, const char *pLogDetail)
{
    W_OperateLog(logFamily, logType, pLogDetail, nullptr);
}
