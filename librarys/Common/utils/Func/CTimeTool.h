#ifndef __TKU_UTILS_CTIMETOOL_H__
#define __TKU_UTILS_CTIMETOOL_H__

#include <utils/UtilsCommon.h>
#include <boost/thread/thread_time.hpp>

namespace tku
{
   /*
    * 得到当前时间点
    */
    DLL_TRANS_UTILS double curtime();

   /*
    * 得到系统从开始运行到现在的秒数
    */
    DLL_TRANS_UTILS double clock();

    /*
     * 得到系统从开始运行到现在的毫秒数
     */
    DLL_TRANS_UTILS double clockMSec();


//    /**
//     * 得到boost::system_time格式的时间，该时间为与当前时间相差seconds秒
//     */
//    DLL_TRANS_UTILS boost::system_time fromNow(double dSeconds);
//
//    /**
//    * 使当前线程暂停
//    */
//    DLL_TRANS_UTILS void sleep(double dSeconds);
//
//    /**
//    * 秒数到日期时间
//    */
//    DLL_TRANS_UTILS r_int64 secondsToTime(r_int64 nSeconds);
//
//    /**
//    * 毫秒数到日期时间
//    */
//    DLL_TRANS_UTILS r_int64 millisecondsToTime(r_int64 nMilliseconds);
//
//    /**
//    * 秒数到日期
//    */
//    DLL_TRANS_UTILS r_int32 secondsToDate(r_int64 seconds);
//
//    /**
//    * 毫秒数到日期
//    */
//    DLL_TRANS_UTILS r_int32 millisecondsToDate(r_int64 milliseconds);
//
//    /**
//    * 毫秒数到星期几：0-6，星期天到星期六
//    */
//    DLL_TRANS_UTILS r_int32 millisecondsToWeek(r_int64 milliseconds);
//
//    /**
//    * 秒数到日期时间
//    */
//    DLL_TRANS_UTILS void secondsToTime(r_int64 seconds, r_int32& date, r_int32& time);
//
//    /**
//    * 毫秒数到日期时间
//    */
//    DLL_TRANS_UTILS void millisecondsToTime(r_int64 milliseconds, r_int32& date, r_int32& time);
//
//    /**
//    * 日期时间到秒数
//    */
//    DLL_TRANS_UTILS r_int64 timeToSeconds(r_int32 year, r_int32 month, r_int32 day, r_int32 hour, r_int32 minute, r_int32 second);
//
//    /**
//     *  秒数到日期时间
//     */
//    DLL_TRANS_UTILS void secondsToDateTime(r_int64 theSeconds, r_int32& year, r_int32& month, r_int32& day, r_int32& hour, r_int32& minute, r_int32& second);
//
//    /**
//    *  秒数到日期时间字符串yyyy-mm-dd hh:mm:ss
//    */
//    DLL_TRANS_UTILS string secondsToDateTimeStr(r_int64 theSeconds);
//    /**
//    *  毫秒数到日期时间字符串yyyy-mm-dd hh:mm:ss
//    */
//    DLL_TRANS_UTILS string millisecondsToDateTimeStr(r_int64 theMilliseconds);
//
//    /**
//    * 日期时间到毫秒数
//    */
//    DLL_TRANS_UTILS r_int64 timeToMilliseconds(r_int32 year, r_int32 month, r_int32 day, r_int32 hour, r_int32 minute, r_int32 second);
//
//    /**
//    * 日期时间到秒数
//    */
//    DLL_TRANS_UTILS r_int64 timeToSeconds(r_int32 date, r_int32 time);
//
//    /**
//    * 日期时间到毫秒数
//    */
//    DLL_TRANS_UTILS r_int64 timeToMilliseconds(r_int32 date, r_int32 time);
//
//    /**
//    * 日期时间到秒数
//    * @param timeStr 标准格式如 "2009-07-14 01:13:30"
//    */
//    DLL_TRANS_UTILS r_int64 timeToSeconds(string timeStr);
//
//    /**
//        * 日期时间到秒数
//    * @param timeStr 标准格式如 "20151114"
//    */
//    DLL_TRANS_UTILS r_int64 dateToSeconds(string timeStr);
//
//    /**
//    * 日期时间到毫秒数
//    * @param timeStr 标准格式如 "2009-07-14 01:13:30"
//    */
//    DLL_TRANS_UTILS r_int64 timeToMilliseconds(string timeStr);
//
//    /**
//    * 日期时间到毫秒数
//    * @param timeStr 标准格式如 "2009-07-14 01:13:30.500"
//    */
//    DLL_TRANS_UTILS r_int64 timeToMillisecondsWithDot(string timeStr);
//
//    /**
//    * 日期时间到秒数
//    * @param datetime - 格式为： 20090714011330 (==>"2009-07-14 01:13:30")
//    */
//    DLL_TRANS_UTILS r_int64 timeToSeconds(r_int64 datetime);
//
//    /**
//    * 日期时间到毫秒数
//    */
//    DLL_TRANS_UTILS r_int64 timeToMilliseconds(r_int64 datetime);
//
//    /**
//    * 秒数到20111101这样的日期，东八区
//    */
//    DLL_TRANS_UTILS r_int32 d8_secondToDate(const r_int64& second);
//    DLL_TRANS_UTILS r_int32 d8_secondToTime(const r_int64& second);
//    DLL_TRANS_UTILS void d8_secondToDateTime(const r_int64& second, r_int32& date, r_int32& time);
//    DLL_TRANS_UTILS r_int64 d8_datetimeToSecond(const r_int32& date, const r_int32& time);
//    DLL_TRANS_UTILS string d8_secondToDateTimeString(const r_int64& second);
//
//    /**
//     *  获取某一个时刻相对于当天0点的秒偏移，东八区
//     */
//    DLL_TRANS_UTILS r_int32 d8_getSecondFromZero(r_int64 second);
//
//    /**
//    * 获取现在时刻对应的是几点，东八区
//    */
//    DLL_TRANS_UTILS r_int32 d8_getHourNow();
//
//    /**
//    * 获取当前时刻对今天0点的秒偏移，东八区
//    */
//    DLL_TRANS_UTILS r_int32 d8_getSecondFromTodayZero();
//
//    // 获取系统时间
//    // 相当于time(0)的精确到毫秒double的版本
//    DLL_TRANS_UTILS double getTime();
//
//
//    /*
//    得到任何一个时点所在天的第一个毫秒
//    */
//    inline r_int64 d8_getmSecondFromZero(r_int64 second)
//    {
//        const r_int64 c_mod = 8 * 3600000;
//        return second - (second + c_mod) % 86400000;
//    }
//    /*
//    70年1月1日周四
//    得到任何一个时点是周几
//    */
//    inline r_int8 getWeekDay(r_int64 time)
//    {
//        r_int8 weekday = (time / 86400000 + 5) % 7;
//        if (weekday == 0)
//        {
//            return 7;
//        }
//        return weekday;
//    }
//
//    /*
//    70年1月1日周四
//    得到任何一个时点所在周的最后一个毫秒
//    */
//    inline r_int64 getWeekEnd(r_int64 time)
//    {
//        return (7 - getWeekDay(time)) * 86400000 + (time / 86400000 + 1) * 86400000 - 1;
//    }
//
//    /*
//    从90504到“09：05：04”的转换
//    */
//    DLL_TRANS_UTILS string getStrTimeByTime(r_int32 time);
//
//    /*
//    从70年的时间偏差拿到x年x月x日 14:23:22文字的func
//    当onlyToday为真的时候，返回的只有14:23:22
//    */
//    DLL_TRANS_UTILS string getFullTextTimeByTime(double time, bool onlyToday = true, const string format = "%04d年%02d月%02d日 %02d:%02d:%02d");
//
//    /*
//    得到任何一个时点所在月的最后一个毫秒
//    */
//    inline r_int64 getMonthEnd(r_int64 time)
//    {
//        r_int32 date = utils::millisecondsToDate(time);
//        r_int32 year = date / 10000;
//        r_int32 month = date % 10000 / 100;
//        r_int32 day = 31;
//        if (month == 2)
//        {
//            if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0)) //闰年
//            {
//                day = 29;
//            }
//            else
//            {
//                day = 28;
//            }
//        }
//        else if (month == 4 || month == 6 || month == 9 || month == 11)
//        {
//            day = 30;
//        }
//
//        return utils::timeToMilliseconds(date + day - date % 100, 0) + 86399999;
//    }
//
//    /*
//    得到任何一个时点所在季度的最后一个毫秒
//    */
//    inline r_int64 getQuarterEnd(r_int64 time)
//    {
//        r_int32 date = utils::millisecondsToDate(time);
//        r_int32 year = date / 10000;
//        r_int32 month = date % 10000 / 100;
//        r_int32 day = 31;
//        if (month < 4)
//        {
//            month = 3;
//            day = 31;
//        }
//        else if (month > 3 && month < 7)
//        {
//            month = 6;
//            day = 30;
//        }
//        else if (month > 6 && month < 10)
//        {
//            month = 9;
//            day = 30;
//        }
//        else
//        {
//            month = 12;
//            day = 31;
//        }
//        return utils::timeToMilliseconds(year * 10000 + month * 100 + day, 0) + 86399999;
//    }
//
//    /*
//    得到任何一个时点所在半年的最后一个毫秒
//    */
//    inline r_int64 getHalfYearEnd(r_int64 time)
//    {
//        r_int32 date = utils::millisecondsToDate(time);
//        r_int32 year = date / 10000;
//        r_int32 month = date % 10000 / 100;
//        r_int32 day = 31;
//        if (month < 7)
//        {
//            month = 6;
//            day = 30;
//        }
//        else
//        {
//            month = 12;
//        }
//
//        return utils::timeToMilliseconds(year * 10000 + month * 100 + day, 0) + 86399999;
//    }
//
//    /*
//    得到任何一个时点所在年的最后一个毫秒
//    */
//    inline r_int64 getYearEnd(r_int64 time)
//    {
//        r_int32 date = utils::millisecondsToDate(time);
//        return utils::timeToMilliseconds(date / 10000 * 10000 + 1231, 0) + 86399999;
//    }
//
//    /*
//    得到两个日期间相差的天数如：20181011 到 20181012 相差1天,格式错误，则返回-1
//    */
//    DLL_TRANS_UTILS r_int32 getDaysBetweenTwoDates(r_int32 firstDate, r_int32 secondDate);
//
//    /*
//    当前时间是否处于对应市场的集合竞价阶段
//    */
//    DLL_TRANS_UTILS bool isInCallAuction(const string& market, const r_int32 time);
//
//    /*
//    当前时间是否处于股票市场的交易时段
//    */
//    DLL_TRANS_UTILS bool isInTradingTime(const string& market = "");
//
//    /*
//    获取当前时间, 类似"2016-10-19 12:00:00"
//    */
//    DLL_TRANS_UTILS string getFormatedCurrentDateTime();
//
//    /*
//    获取当前日期, 类似"20161019"
//    */
//    DLL_TRANS_UTILS string getFormatedCurrentDate();
//
//    /*
//    判断日期是否是今天, 参数格式类似"20161019"
//    */
//    DLL_TRANS_UTILS bool isToday(const string& date);
//
//    /*
//    根据任意一个时点判断星期几 Kim larsson calculation formula
//    */
//    DLL_TRANS_UTILS r_int8 timeToWeekDay(r_int64 time);
//
//    /*
//    根据任意一个日期判断星期几 Kim larsson calculation formula
//    */
//    DLL_TRANS_UTILS r_int8 dateToWeekDay(r_int32 date);
//
//#ifndef WIN32
//    DLL_TRANS_UTILS double clockNanoSec();
//#endif // !WIN32
}

#ifdef WIN32
    #define LOCAL_TIME(t, ret) localtime_s(&ret, &t);
#else
    #define LOCAL_TIME(t, ret) localtime_r(&t, &ret);
#endif

#ifdef WIN32
    #define UTC_TIME(t, ret) gmtime_s(&ret, &t);
#else
    #define UTC_TIME(t, ret) gmtime_r(&t, &ret);
#endif


#endif //UTILS_Time_H