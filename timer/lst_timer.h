#ifndef LST_TIMER
#define LST_TIMER

#include<vector>
#include<netinet/in.h>
#include<time.h>
#include "../log/log.h"

class util_timer;

struct client_data
{
    sockaddr_in address;
    int sockfd;
    util_timer *timer;
};

class util_timer
{
public:
    util_timer():cb_func(NULL),user_data(NULL){}
    time_t expire;
    void (* cb_func)(client_data *);
    client_data *user_data;
};
struct TimerCmp
{
    bool operator()(const util_timer* a,const util_timer* b) const{
        return a->expire>b->expire;
    }
};

class time_heap
{
    std::vector<util_timer*> heap_;
public:
    time_heap(){heap_.reserve(64);}
    ~time_heap()
    {
        for(int i=0;i<heap_.size();i++)
        {
            delete heap_[i];
        }
        heap_.clear();
    }

    void add_timer(util_timer *timer)
    {
        if(!timer) return;
        heap_.push_back(timer);
        int i=heap_.size()-1;
        int parent=(i-1)/2;
        while(i>0)
        {
            if(heap_[parent]->expire <=heap_[i]->expire)break;
            i=parent;
            parent=(i-1)/2;
        }
    }

    void del_timer(util_timer *timer)
    {
        if(!timer)return ;
        timer->cb_func=NULL;
    }

    void adjust_timer(util_timer *timer)
    {
        add_timer(timer);
    }

    util_timer* top()const
    {
        if(heap_.empty())return NULL;
        return heap_.front();
    }

    void pop_timer()
    {
        if(heap_.empty())
        {
            return ;
        }
        std::swap(heap_.front(),heap_.back());
        heap_.pop_back();
        if(!heap_.empty())
        {
            int i=0;
            int child=i*2+1;
            while(child < heap_.size())
            {
                if(child+1 <heap_.size() && heap_[child+1]->expire < heap_[child] ->expire)
                {
                    child++;
                }
                if(heap_[i]->expire <= heap_[child]->expire)break;
                std::swap(heap_[i],heap_[child]);
                i=child;
                child=i*2+1;
            }
        }
    }

    void tick()
    {
        util_timer *tmp=heap_.front();
        time_t cur=time(NULL);
        while(!heap_.empty())
        {
            util_timer *timer=heap_.front();
            if(!timer)
            {
                pop_timer();
                continue;
            }
            if(timer->expire>cur)
            {
                break;
            }
            if(timer->cb_func)
            {
                timer->cb_func(timer->user_data);
            }
            pop_timer();
            delete timer;
        }
    }

    bool empty() const {return heap_.empty();}
};

class Utils
{
public:
    Utils() {}
    ~Utils() {}

    void init(int timeslot);

    //对文件描述符设置非阻塞
    int setnonblocking(int fd);

    //将内核事件表注册读事件，ET模式，选择开启EPOLLONESHOT
    void addfd(int epollfd, int fd, bool one_shot, int TRIGMode);

    //信号处理函数
    static void sig_handler(int sig);

    //设置信号函数
    void addsig(int sig, void(handler)(int), bool restart = true);

    //定时处理任务，重新定时以不断触发SIGALRM信号
    void timer_handler();

    void show_error(int connfd, const char *info);

public:
    static int *u_pipefd;
    time_heap m_timer_lst;
    static int u_epollfd;
    int m_TIMESLOT;
};

void cb_func(client_data *user_data);

#endif
