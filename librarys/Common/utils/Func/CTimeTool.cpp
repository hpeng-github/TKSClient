#include "CTimeTool.h"

#ifdef _WIN32_WINNT
    #include <windows.h>
#else
    #include <sys/time.h>
#endif

namespace tku
{
    double curtime()
    {
        /* There are three ways to get the time:
        (1) gettimeofday() -- resolution in microseconds
        (2) ftime() -- resolution in milliseconds
        (3) time() -- resolution in seconds
        In all cases the return value is a float in seconds.
        Since on some systems (e.g. SCO ODT 3.0) gettimeofday() may
        fail, so we fall back on ftime() or time().
        Note: clock resolution does not imply clock accuracy! */
#ifndef _WIN32_WINNT
        timeval tv;
        gettimeofday(&tv, 0); //gettimeofday does not support TZ adjust on Linux.
        return (double)tv.tv_sec + tv.tv_usec * 0.000001;
#endif 
        return 0.0;
    }

    double clock()
    {
#ifdef _WIN32_WINNT
        static boost::posix_time::ptime s_start = boost::posix_time::from_time_t(0);
        boost::posix_time::ptime now = boost::posix_time::microsec_clock::universal_time();
        boost::posix_time::time_duration d = now - s_start;
        return (double)d.total_microseconds() / 1000000;
#else
        static double startedTime = 0.0;
        if (startedTime < 1e-3)
            startedTime = curtime();
        return curtime() - startedTime;
#endif
    }

    double clockMSec()
    {
        return clock() * 1000.0;
    }

//    boost::system_time fromNow(double dSeconds)
//    {
//        boost::xtime xt;
//        boost::xtime_get(&xt, boost::TIME_UTC_);
//        xt.sec += (r_int32)dSeconds;
//        xt.nsec += boost::xtime::xtime_nsec_t((dSeconds - (r_int32)dSeconds) * 1e9);
//        return xt;
//    }
//
//    void sleep(double dSeconds)
//    {
//        boost::thread::sleep(fromNow(dSeconds));
//    }
//
//    string getStrTimeByTime(r_int32 time)
//    {
//        char* str = new char[9];
//        memset(str, 0, 9);
//        sprintf(str, "%02d:%02d:%02d", time / 10000, time % 10000 / 100, time % 100);
//        string t(str);
//        delete[] str;
//        return t;
//    }
//
//    string getFullTextTimeByTime(double dTime, bool bToday, const string& format)
//    {
//        r_int32 date, time;
//        secondsToTime((r_int32)dTime, date, time);
//        char* str = new char[30];
//        memset(str, 0, 30);
//        if (bToday)
//        {
//            sprintf(str, "%02d:%02d:%02d", time / 10000, time % 10000 / 100, time % 100);
//        }
//        else
//        {
//            sprintf(str, format.c_str(), date / 10000, date % 10000 / 100, date % 100, time / 10000, time % 10000 / 100, time % 100);
//        }
//        string t(str);
//        delete[] str;
//        return t;
//    }
//
//    r_int32 d8_getSecondFromZero(r_int64 second)
//    {
//        const r_int64 c_mod = 8 * 3600;
//        return (second + c_mod) % 86400;
//    }
//
//    r_int32 d8_getHourNow()
//    {
//        r_int64 nowSeconds = time(nullptr);
//        time_t _seconds = nowSeconds + 8 * 3600;
//        struct tm tt;
//        UTC_TIME(_seconds, tt);
//        return tt.tm_hour;
//    }
//
//    r_int32 d8_getSecondFromTodayZero()
//    {
//        r_int64 nowsecond = time(nullptr);
//        return d8_getSecondFromZero(nowsecond);
//    }
//
//    r_int64 secondsToTime(r_int64 seconds)
//    {
//        time_t _seconds = seconds;
//        r_int64 _time;
//        struct tm tt;
//
//        LOCAL_TIME(_seconds, tt);
//
//        _time = (tt.tm_year + 1900) * 10000 + (tt.tm_mon + 1) * 100 + tt.tm_mday;
//        _time = _time * 1000000 + tt.tm_hour * 10000 + tt.tm_min * 100 + tt.tm_sec;
//
//        return _time;
//    }
//
//    r_int64 millisecondsToTime(r_int64 milliseconds)
//    {
//        time_t _seconds = milliseconds / 1000;
//        r_int64 _time;
//        struct tm tt;
//
//        LOCAL_TIME(_seconds, tt);
//
//        _time = (tt.tm_year + 1900) * 10000 + (tt.tm_mon + 1) * 100 + tt.tm_mday;
//        _time = _time * 1000000 + tt.tm_hour * 10000 + tt.tm_min * 100 + tt.tm_sec;
//
//        return _time;
//    }
//
//    r_int32 secondsToDate(r_int64 seconds)
//    {
//        time_t _seconds = seconds;
//        struct tm tt;
//
//        LOCAL_TIME(_seconds, tt);
//
//        return (tt.tm_year + 1900) * 10000 + (tt.tm_mon + 1) * 100 + tt.tm_mday;
//    }
//
//    r_int32 millisecondsToDate(r_int64 milliseconds)
//    {
//        return secondsToDate(milliseconds / 1000);
//    }
//
//    r_int32 millisecondsToWeek(r_int64 milliseconds)
//    {
//        time_t _seconds = milliseconds / 1000;
//        struct tm tt;
//
//        LOCAL_TIME(_seconds, tt);
//
//        return tt.tm_wday;
//    }
//
//    void secondsToTime(r_int64 seconds, r_int32& date, r_int32& time)
//    {
//        time_t _seconds = seconds;
//        struct tm tt;
//
//        LOCAL_TIME(_seconds, tt);
//
//        date = (tt.tm_year + 1900) * 10000 + (tt.tm_mon + 1) * 100 + tt.tm_mday;
//        time = tt.tm_hour * 10000 + tt.tm_min * 100 + tt.tm_sec;
//    }
//
//    void millisecondsToTime(r_int64 milliseconds, r_int32& date, r_int32& time)
//    {
//        time_t _seconds = milliseconds / 1000;
//        struct tm tt;
//
//        LOCAL_TIME(_seconds, tt);
//
//        date = (tt.tm_year + 1900) * 10000 + (tt.tm_mon + 1) * 100 + tt.tm_mday;
//        time = tt.tm_hour * 10000 + tt.tm_min * 100 + tt.tm_sec;
//    }
//
//    r_int64 timeToSeconds(r_int32 year, r_int32 month, r_int32 day, r_int32 hour, r_int32 minute, r_int32 second)
//    {
//        if (0 >= (r_int32)(month -= 2))
//        {
//            /**//* 1..12 -> 11,12,1..10 */
//            month += 12;      /**//* Puts Feb last since it has leap day */
//            year -= 1;
//        }
//
//        return ((((r_int64)(year / 4 - year / 100 + year / 400 + 367 * month / 12 + day) + year * 365 - 719499) * 24 + hour - 8) /**//* now have hours */ /* we are in china which is in east 8th ditrict */
//            * 60 + minute) /**//* now have minutes */
//            * 60 + second; /**//* finally seconds */
//    }
//
//    void secondsToDateTime(r_int64 theSeconds, r_int32& year, r_int32& month, r_int32& day, r_int32& hour, r_int32& minute, r_int32& second)
//    {
//        r_int32 nDate = 0;
//        r_int32 nTime = 0;
//        d8_secondToDateTime((r_int32)theSeconds, nDate, nTime);
//
//        year = nDate / 10000;
//        nDate %= 10000;
//        month = nDate / 100;
//        nDate %= 100;
//        day = nDate;
//
//        hour = nTime / 10000;
//        nTime %= 10000;
//        minute = nTime / 100;
//        nTime %= 100;
//        second = nTime;
//    }
//
//    string secondsToDateTimeStr(r_int64 theSeconds)
//    {
//        r_int32 year;
//        r_int32 month;
//        r_int32 day;
//        r_int32 hour;
//        r_int32 minute;
//        r_int32 second;
//        secondsToDateTime(theSeconds, year, month, day, hour, minute, second);
//        return (boost::format("%04d-%02d-%02d %02d:%02d:%02d") % year % month % day % hour % minute % second).str();
//    }
//
//    string millisecondsToDateTimeStr(r_int64 theMilliseconds)
//    {
//        return secondsToDateTimeStr(theMilliseconds / 1000);
//    }
//
//    r_int64 timeToMilliseconds(r_int32 year, r_int32 month, r_int32 day, r_int32 hour, r_int32 minute, r_int32 second)
//    {
//        return (r_int64)timeToSeconds(year, month, day, hour, minute, second) * 1000;
//    }
//
//    r_int64 timeToSeconds(r_int32 date, r_int32 time)
//    {
//        return timeToSeconds(date / 10000, date % 10000 / 100, date % 100, time / 10000, time % 10000 / 100, time % 100);
//    }
//
//    r_int64 timeToMilliseconds(r_int32 date, r_int32 time)
//    {
//        return (r_int64)timeToSeconds(date, time) * 1000;
//    }
//
//    r_int64 timeToSeconds(r_int64 datetime)
//    {
//        r_int32 _date = r_int32(datetime / 1000000);
//        r_int32 _time = r_int32(datetime % 1000000);
//
//        return timeToSeconds(_date / 10000, _date % 10000 / 100, _date % 100, _time / 10000, _time % 10000 / 100, _time % 100);
//    }
//
//    r_int64 timeToMilliseconds(r_int64 datetime)
//    {
//        return (r_int64)timeToSeconds(datetime) * 1000;
//    }
//
//    r_int32 d8_secondToDate(const r_int64& second)
//    {
//        time_t _seconds = second + 8 * 3600;
//        struct tm tt;
//        UTC_TIME(_seconds, tt);
//        return (tt.tm_year + 1900) * 10000 + (tt.tm_mon + 1) * 100 + tt.tm_mday;
//    }
//
//    r_int32 d8_secondToTime(const r_int64& second)
//    {
//        time_t _seconds = second + 8 * 3600;
//        struct tm tt;
//
//        UTC_TIME(_seconds, tt);
//
//        return tt.tm_hour * 10000 + tt.tm_min * 100 + tt.tm_sec;
//    }
//
//    void d8_secondToDateTime(const r_int64& second, r_int32& date, r_int32& time)
//    {
//        time_t _seconds = second + 8 * 3600;
//        struct tm tt;
//
//        UTC_TIME(_seconds, tt);
//
//        date = (tt.tm_year + 1900) * 10000 + (tt.tm_mon + 1) * 100 + tt.tm_mday;
//        time = tt.tm_hour * 10000 + tt.tm_min * 100 + tt.tm_sec;
//    }
//
//    r_int64 d8_datetimeToSecond(const r_int32& date, const r_int32& time)
//    {
//        r_int32 year = date / 10000;
//        r_int32 month = date % 10000 / 100;
//        r_int32 day = date % 100;
//        r_int32 hour = time / 10000;
//        r_int32 minute = time % 10000 / 100;
//        r_int32 second = time % 100;
//
//        if (0 >= (r_int32)(month -= 2))
//        {
//            month += 12;
//            year -= 1;
//        }
//
//        return ((((r_int64)(year / 4 - year / 100 + year / 400 + 367 * month / 12 + day) + year * 365 - 719499) * 24 + hour - 8)
//            * 60 + minute)
//            * 60 + second;
//    }
//
//    string d8_secondToDateTimeString(const r_int64& second)
//    {
//        r_int32 theYear = 0;
//        r_int32 theMonth = 0;
//        r_int32 theDay = 0;
//        r_int32 theHour = 0;
//        r_int32 theMinute = 0;
//        r_int32 theSecond = 0;
//        secondsToDateTime(second, theYear, theMonth, theDay, theHour, theMinute, theSecond);
//        return (boost::format("%02d-%02d-%02d %02d:%02d:%02d") % theYear % theMonth % theDay % theHour % theMinute % theSecond).str();
//    }
//
//    r_int64 timeToSeconds(string timeStr)
//    {
//        r_int64 datetime = 0;
//
//        boost::algorithm::replace_all(timeStr, "-", "");
//        boost::algorithm::replace_all(timeStr, " ", "");
//        boost::algorithm::replace_all(timeStr, ":", "");
//
//        datetime = boost::lexical_cast<r_int64>(timeStr);
//
//        return timeToSeconds(datetime);
//    }
//
//    r_int64 timeToMilliseconds(string timeStr)
//    {
//        return (r_int64)timeToSeconds(timeStr) * 1000;
//    }
//
//    r_int64 dateToSeconds(string timeStr)
//    {
//        r_int64 datetime = 0;
//        datetime = boost::lexical_cast<r_int64>(timeStr) * 1000000;
//        return timeToSeconds(datetime);
//    }
//
//    r_int64 timeToMillisecondsWithDot(string timeStr)
//    {
//        double datetime = 0;
//
//        boost::algorithm::replace_all(timeStr, "-", "");
//        boost::algorithm::replace_all(timeStr, " ", "");
//        boost::algorithm::replace_all(timeStr, ":", "");
//
//        try
//        {
//            datetime = boost::lexical_cast<double>(timeStr);
//        }
//        catch (...)
//        {
//            datetime = 0;
//        }
//
//        r_int64 sec = (r_int64)datetime;
//        r_int64 millsec = (r_int64)(datetime * 1000) % 1000;
//
//        return (r_int64)timeToSeconds(sec) * 1000 + millsec;
//    }
//
//    double getTime()
//    {
//        static boost::posix_time::ptime s_start = boost::posix_time::from_time_t(0);
//        boost::posix_time::ptime now = boost::posix_time::microsec_clock::universal_time();
//        boost::posix_time::time_duration d = now - s_start;
//        return (double)d.total_milliseconds() / 1000;
//    }
//
//    static double floattime();
//
//    double floattime()
//    {
//        /* There are three ways to get the time:
//        (1) gettimeofday() -- resolution in microseconds
//        (2) ftime() -- resolution in milliseconds
//        (3) time() -- resolution in seconds
//        In all cases the return value is a float in seconds.
//        Since on some systems (e.g. SCO ODT 3.0) gettimeofday() may
//        fail, so we fall back on ftime() or time().
//        Note: clock resolution does not imply clock accuracy! */
//#ifndef _WIN32_WINNT
//        timeval tv;
//        gettimeofday(&tv, 0); //gettimeofday does not support TZ adjust on Linux.
//        return (double)tv.tv_sec + tv.tv_usec * 0.000001;
//#endif 
//        return 0.0;
//    }
//
//    r_int32 getDaysBetweenTwoDates(r_int32 firstDate, r_int32 secondDate)
//    {
//        try
//        {
//            boost::gregorian::date d1(boost::gregorian::from_undelimited_string(lexical_cast<string>(min(firstDate, secondDate))));
//            boost::gregorian::date d2(boost::gregorian::from_undelimited_string(lexical_cast<string>(max(firstDate, secondDate))));
//            boost::gregorian::date_period dp(d1, d2);
//            return dp.length().unit().days();
//        }
//        catch (...)
//        {
//            return -1;
//        }
//
//    }
//
//    bool isInCallAuction(const string& market, const r_int32 time)
//    {
//        bool isAuction = false;
//        if (isStockMarket(market))
//        {
//            if (time >= 91500 && time < 92500)
//                isAuction = true;
//            else if (market == MARKET_SHENZHEN)
//            {
//                if (time >= 145700 && time <= 150000)
//                    isAuction = true;
//            }
//        }
//
//        return isAuction;
//    }
//
//    bool isInTradingTime(const string& market)
//    {
//        bool trading = false;
//        time_t now = time(nullptr);
//        r_int32 date = 0;
//        r_int32 time = 0;
//        secondsToTime((r_int32)now, date, time);
//        struct tm tt;
//        LOCAL_TIME(now, tt);
//
//        if (isShanghaiFuture(market) || isIntlEnergyFuture(market))
//        {
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5)
//                && ((time > 90000 && time < 101500) || (time > 103000 && time < 113000) || (time > 133000 && time < 150000) || (time > 210000 && time < 240000))
//                || (tt.tm_wday >= 2 && tt.tm_wday <= 6 && time > 0 && time < 23000)
//                )
//            {
//                trading = true;
//            }
//        }
//        else if (isDalianFuture(market) || isZhengzhouFuture(market))
//        {
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5)
//                && ((time > 90000 && time < 101500) || (time > 103000 && time < 113000) || (time > 133000 && time < 150000) || (time > 210000 && time < 233000))
//                )
//            {
//                trading = true;
//            }
//        }
//        else if (isZhongjinFuture(market))
//        {
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5)
//                && ((time > 92500 && time < 113000) || (time > 130000 && time < 150000))
//                )
//            {
//                trading = true;
//            }
//        }
//        else if (isHGTMarket(market) || isSGTMarket(market))
//        {
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5)
//                && ((time > 90000 && time < 120000) || (time > 130000 && time < 161100))
//                )
//            {
//                trading = true;
//            }
//        }
//        else if (isShanghaiMarket(market))
//        {
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5)
//                && ((time > 91500 && time < 92500) || (time > 93000 && time < 113000) || (time > 130000 && time < 160000))
//                )
//            {
//                trading = true;
//            }
//        }
//        else if (isShenzhenMarket(market))
//        {
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5)
//                && ((time > 91500 && time < 92500) || (time > 93000 && time < 113000) || (time > 130000 && time < 160000))
//                )
//            {
//                trading = true;
//            }
//        }
//        else if (isGoldMarket(market))
//        {
//            //上午：9:00至11:30，下午：13:30至15:30，夜间：20:00至次02:30  中立仓是15:00到15:40
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5) && ((time > 90000 && time < 113000) || (time > 133000 && time < 154000) || (time > 195000 && time < 240000)) || (tt.tm_wday >= 2 && tt.tm_wday <= 6 && time > 0 && time < 23000)
//                )
//            {
//                trading = true;
//            }
//        }
//        else
//        {
//            if (
//                (tt.tm_wday >= 1 && tt.tm_wday <= 5)
//                && ((time > 91500 && time < 113000) || (time > 130000 && time < 150000))
//                )
//            {
//                trading = true;
//            }
//        }
//        return trading;
//    }
//
//    string getFormatedCurrentDateTime()
//    {
//        boost::posix_time::ptime now = boost::posix_time::second_clock::local_time();
//        return boost::gregorian::to_iso_extended_string(now.date()) + " " + boost::posix_time::to_simple_string(now.time_of_day());
//    }
//
//    string getFormatedCurrentDate()
//    {
//        boost::posix_time::ptime now = boost::posix_time::second_clock::local_time();
//        return boost::gregorian::to_iso_string(now.date());
//    }
//
//    bool isToday(const string& date)
//    {
//        return !getFormatedCurrentDate().compare(date);
//    }
//
//    r_int8 timeToWeekDay(r_int64 time)
//    {
//
//        r_int32 date = secondsToDate(time);
//        return dateToWeekDay(date);
//    }
//
//    r_int8 dateToWeekDay(r_int32 date)
//    {
//        r_int8 weekday = -1;
//        r_int32 year = date / 10000;
//        r_int32 month = date % 10000 / 100;
//        r_int32 day = date % 100;
//        if (1 == month || 2 == month)
//        {
//            month += 12;
//            year--;
//        }
//        weekday = (day + 1 + 2 * month + 3 * (month + 1) / 5 + year + year / 4 - year / 100 + year / 400) % 7;
//        if (0 == weekday)
//        {
//            weekday = 7;
//        }
//        return weekday;
//    }
//
//#ifndef WIN32
//    double clockNanoSec()
//    {
//        struct timespec time_nano = { 0, 0 };
//        clock_gettime(CLOCK_REALTIME, &time_nano);
//        return (double)time_nano.tv_sec * 1000000000 + time_nano.tv_nsec;
//    }
//#endif // !WIN32
}