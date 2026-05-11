#ifndef REDIS_H
#define REDIS_H

#include <hiredis/hiredis.h>
#include <string>
#include <queue>
#include "../lock/locker.h"

class Redis {
public:
    static Redis* get_instance();
    bool init(std::string host, int port, std::string password);
    bool connect();
    void destroy();
    
    // 基础的get和set操作
    std::string get(std::string key);
    bool set(std::string key, std::string value);

private:
    Redis();
    ~Redis();

    std::string m_host;
    int m_port;
    std::string m_password;
    redisContext *m_context;
    locker m_lock; // 互斥锁保证线程安全
    int m_close_log;
};

#endif