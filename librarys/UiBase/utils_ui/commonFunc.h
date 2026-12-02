/***
  *  公共函数
  *
  *  @since  2022-9-4
***/

#ifndef __TKU_UTILS_UI_COMMONFUNC_H__
#define __TKU_UTILS_UI_COMMONFUNC_H__

#include "utils/Func/commonDef.h"

namespace tkb
{
    template <typename T>
    inline void safeDeletePtr(QPointer<T>& p)
    {
        if (nullptr != p)
        {
            delete p;
            p = nullptr;
        }
    }

    template <typename T>
    inline void safeDeleteQObject(T*& pObj)
    {
        if (nullptr != pObj)
        {
            pObj->deleteLater();
            pObj = nullptr;
        }
    }



    // int精度转EFormatFlag精度位
    DLL_TRANS_UIUTILS tku::EFormatFlag precisionToFlag(r_int32 nPrecision);

    // format
    DLL_TRANS_UIUTILS QString formatInt(r_int32 nValue, tku::EFormatFlag flag = tku::FNF_NONE, const QString& qsDefault = "-");
    DLL_TRANS_UIUTILS QString formatDouble(double dValue, tku::EFormatFlag flag = tku::FNF_NONE, const QString& qsDefault = "-");
    DLL_TRANS_UIUTILS QString formatDoubleSF(double dValue, tku::EFormatFlag flag = tku::FNF_SEGMENTED_FOUR);
    DLL_TRANS_UIUTILS QString formatLonglong(r_int64 llValue, tku::EFormatFlag flag = tku::FNF_NONE, const QString& qsDefault = "-");
    // 大数格式化: >=1亿显示"X.XX亿", >=1万显示"X.XX万", 否则原值
    DLL_TRANS_UIUTILS QString formatLargeNumber(double dValue, tku::EFormatFlag flag = tku::FNF_NONE, const QString& qsDefault = "-");

    // ui
    DLL_TRANS_UIUTILS QRect centerRect(const QRect& rt, r_int32 nWidth, r_int32 nHeight);
    DLL_TRANS_UIUTILS double distance(QPoint p1, QPoint p2);
    DLL_TRANS_UIUTILS void limitWidth(QString& qsText, const QFont& fnt, r_int32 nWidth, const QString& qsPostFix);
    DLL_TRANS_UIUTILS QSize limitWidth(QVector<QStaticTextQtr>& texts, r_int32 nWidth, const QVector<QStaticTextQtr>& postfix);
}
#endif
