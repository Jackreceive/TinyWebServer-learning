#include "redis.h"
#include "../log/log.h"
#include <cstring>

Redis::Redis() : m_context(NULL),m_close_log(0) {}

Redis::~Redis() {
    destroy();
}

Redis* Redis::get_instance() {
    static Redis instance;
    return &instance;
}

bool Redis::init(std::string host, int port, std::string password) {
    m_host = host;
    m_port = port;
    m_password = password;
    return connect();
}

bool Redis::connect() {
    m_context = redisConnect(m_host.c_str(), m_port);
    if (m_context == NULL || m_context->err) {
        if (m_context) {
            LOG_ERROR("Redis connect error: %s", m_context->errstr);
            redisFree(m_context);
            m_context = NULL;
        } else {
            LOG_ERROR("Redis connect error: can't allocate redis context");
        }
        return false;
    }
    // 如果有密码，需要AUTH
    if (!m_password.empty()) {
        redisReply *reply = (redisReply *)redisCommand(m_context, "AUTH %s", m_password.c_str());
        if (reply->type == REDIS_REPLY_ERROR) {
            LOG_ERROR("Redis auth failed");
            freeReplyObject(reply);
            return false;
        }
        freeReplyObject(reply);
    }
    LOG_INFO("Redis connect success");
    return true;
}

std::string Redis::get(std::string key) {
    m_lock.lock();
    // 确保连接有效，断线重连逻辑可在此处优化
    if(!m_context && !connect()) {
         m_lock.unlock();
         return "";
    }
    
    redisReply *reply = (redisReply *)redisCommand(m_context, "GET %s", key.c_str());
    std::string value = "";
    if (reply->type == REDIS_REPLY_STRING) {
        value = reply->str;
    }
    freeReplyObject(reply);
    m_lock.unlock();
    return value;
}

bool Redis::set(std::string key, std::string value) {
    m_lock.lock();
    if(!m_context && !connect()) {
         m_lock.unlock();
         return false;
    }
    
    redisReply *reply = (redisReply *)redisCommand(m_context, "SET %s %s", key.c_str(), value.c_str());
    bool success = false;
    if (!(reply == NULL || reply->type == REDIS_REPLY_ERROR)) {
        success = true;
    }
    freeReplyObject(reply);
    m_lock.unlock();
    return success;
}

void Redis::destroy() {
    if (m_context) {
        redisFree(m_context);
        m_context = NULL;
    }
}