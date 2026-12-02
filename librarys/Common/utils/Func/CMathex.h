#ifndef __TKU_UTILS_CMATHEX_H__
#define __TKU_UTILS_CMATHEX_H__

#include "CTypes.h"
#include "commonFunc.h"
#include <math.h>
#include <boost/lexical_cast.hpp>

using namespace std;

#define FLOAT_ERROR 1e-5  // 浮点误差值
#define FLOAT_ERROR_HIGH 1e-8  // 浮点误差值
#define ARRAYLEN(x) ((sizeof((x)) / (sizeof(((x)[0])))))

namespace tku
{
    const double IllegalDouble = (std::numeric_limits<double>::max)();
    const r_int32 IllegalInt32 = (std::numeric_limits<r_int32>::max)();
    const r_int64 IllegalInt64 = (std::numeric_limits<r_int64>::max)();
    //--------------------------------------------------------------------------

   /**
    * value <= 1e-5
    */
    inline bool isZero(const double& value) { return fabs(value) <= FLOAT_ERROR; }
    inline bool isZero(const double& value, const double& dTick) { return fabs(value) <= dTick; }
    inline bool isZeroHigh(const double& value) { return fabs(value) <= FLOAT_ERROR_HIGH; }

   /**
    * value > 1e-5
    */
    inline bool isGreaterThanZero(const double& value) { return value > FLOAT_ERROR; }

   /**
    * value < -1e-5
    */
    inline bool isLessThanZero(const double& value) { return value < -1 * FLOAT_ERROR; }

   /**
    * left - right <=  1e-5
    */
    inline bool isEqual(const double& left, const double& right) { return isZero(left - right); }

    /**
     * left - right <=  dTick
    **/
    inline bool isEqual(const double& left, const double& right, const double& dTick)
    {
        if (fabs(left - right) < dTick)
        {
            return true;
        }
        return false;
    }

    /**
     *  value - (r_int32)value <= 1e-5
     */
    inline bool isInt(const double& value) { return isEqual(value, (const double&)((r_int32)value)); }

    /**
     *  value - (r_int32)value <= dTick
     */
    inline bool isInt(const double& value, const double& dTick) { return isEqual(value, (const double&)((r_int32)value), dTick); }

    /**
     *  left > right => left - right > 1e-5
     */
    inline bool isGreater(const double& left, const double& right) { return isGreaterThanZero(left - right); }

    /**
     *  left < right => left - right > dTick
     */
    inline bool isGreater(const double& left, const double& right, const double& dTick) { return (left - right) > dTick; }

    /**
     *  left > right => left - right >= 1e-5
     */
    inline bool isGreaterEqual(const double& left, const double& right) { return !isLessThanZero(left - right); }

    /**
     *  left < right => left - right < -1e-5
     */
    inline bool isLess(const double& left, const double& right) { return isLessThanZero(left - right); }

    /**
     *  left < right => left - right < dTick
     */
    inline bool isLess(const double& left, const double& right, const double& dTick) { return (right - left) > dTick; }

    /**
     *  left < right => left - right <= -1e-5
     */
    inline bool isLessEqual(const double& left, const double& right) { return !isGreaterThanZero(left - right); }

    /**
     *  left < right => left - right <= dTick
     */
    inline bool isLessEqual(const double& left, const double& right, const double& dTick) { return !isGreater(left, right, dTick); }

    /**
     *  left > right => left - right >= dTick
     */
    inline bool isGreaterEqual(const double& left, const double& right, const double& dTick) { return !isLess(left, right, dTick); }

    /**
     *  获取浮点数精度
    */
    inline r_int32 doubleHighPrecision(const double& dValue , r_int32 nCount)
    {
        std::stringstream ss;
        ss << std::setprecision(nCount) << std::fixed << dValue;
        string tmpStr = ss.str();
        vector<string> vec;
        boost::split(vec, tmpStr, boost::is_any_of("."));
        if (2 == vec.size())
        {
            string& str = vec[1];
            while (!str.empty())
            {
                if (str[str.length() - 1] == '0')
                {
                    str.erase(str.end() - 1);
                }
                else
                {
                    break;
                }
            }

            return (r_int32)str.size();
        }
        else
        {
            return 2;
        }
    }

    /**
     *  获取浮点数精度
     */
    inline r_int32 doublePrecision(const double& dValue)
    {
        if (dValue == invalidValue<double>())
        {
            return 2;
        }

        r_int32 nPrecision = 0;
        if (dValue >= 1e-6)
        {
            r_int32 nMaxPrecision = 10;
            double nowTick = dValue;
            while (!isInt(nowTick, (dValue <= FLOAT_ERROR ? 1e-6 : FLOAT_ERROR)) && nPrecision <= nMaxPrecision)
            {
                nowTick *= 10.0;
                nPrecision++;
            }
        }
        else
        {
            nPrecision = doubleHighPrecision(dValue, 15);
        }
        return nPrecision;
    }

    template <typename T>
    inline T add(const T& left, const T& right, bool bIgnoreInvalid = true)
    {
        T ret = invalidValue<T>();
        if (bIgnoreInvalid)
        {
            if (!isInvalidValue(left))
            {
                ret = left;
            }

            if (!isInvalidValue(right))
            {
                if (isInvalidValue(ret))
                {
                    ret += right;
                }
                else 
                {
                    ret = right;
                }
            }
        }
        else
        {
            if (!isInvalidValue(left) && !isInvalidValue(right))
            {
                ret = left + right;
            }
        }
        return ret;
    }

    /**
     *  判断浮点数为最小值
     */
#ifdef WIN32
    inline bool isMinDouble(const double& value) { return DBL_MIN == value || -HUGE_VAL == value; }
#else
    inline bool isMinDouble(const double& value) { return isEqual(-HUGE_VAL, value); }
#endif // WIN32

    /**
     *  判断浮点数为最大值
     */
#ifdef WIN32
    inline bool isMaxDouble(const double& value) { return DBL_MAX == value || HUGE_VAL == value; }
#else
    inline bool isMaxDouble(const double& value) { return isEqual(HUGE_VAL, value); }
#endif // WIN32

    inline r_int32 round(const double& value) { return (r_int32)floor(value + 0.5); }
    inline r_int64 round64(const double& value) { return (r_int64)floor(value + 0.5); }

    inline r_int64 abs64(r_int64 num)
    {
#ifdef WIN32
        return _abs64(num);
#else
        return (num >= 0 ? num : -num);
#endif
    }
}

#endif //__TKU_UTILS_CMATHEX_H__
