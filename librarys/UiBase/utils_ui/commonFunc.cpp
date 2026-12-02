#include "commonFunc.h"
#include <utils/Func/CMathex.h>

namespace tkb
{
    static r_int32 precisionFromFlag(tku::EFormatFlag flag)
    {
        if (flag & tku::FNF_PRECISION_0) return 0;
        if (flag & tku::FNF_PRECISION_1) return 1;
        if (flag & tku::FNF_PRECISION_2) return 2;
        if (flag & tku::FNF_PRECISION_3) return 3;
        if (flag & tku::FNF_PRECISION_4) return 4;
        if (flag & tku::FNF_PRECISION_5) return 5;
        if (flag & tku::FNF_PRECISION_6) return 6;
        return 2;
    }

    tku::EFormatFlag precisionToFlag(r_int32 nPrecision)
    {
        switch (nPrecision)
        {
        case 0: return tku::FNF_PRECISION_0;
        case 1: return tku::FNF_PRECISION_1;
        case 2: return tku::FNF_PRECISION_2;
        case 3: return tku::FNF_PRECISION_3;
        case 4: return tku::FNF_PRECISION_4;
        case 5: return tku::FNF_PRECISION_5;
        case 6: return tku::FNF_PRECISION_6;
        default: return tku::FNF_PRECISION_2;
        }
    }

    QString formatInt(r_int32 nValue, tku::EFormatFlag flag /*= tku::FNF_NONE*/, const QString& qsDefault /*= "-"*/)
    {
        if (tku::isInvalidValue<r_int32>(nValue) && (flag & tku::FNF_SHOW_INVALID))
        {
            return qsDefault;
        }

        QString qsValue = QString::number(nValue);
        if (flag & tku::FNF_SEGMENTED_THREE || flag & tku::FNF_SEGMENTED_FOUR)
        {
            r_int32 nDelt = (flag & tku::FNF_SEGMENTED_THREE ? 3 : (flag & tku::FNF_SEGMENTED_FOUR) ? 4 : 1);

            r_int32 nIndex = static_cast<r_int32>(qsValue.size() - nDelt);
            for (; nIndex > 0;)
            {
                if (flag & tku::FNF_SEGMENTED_COMMA)
                {
                    qsValue = qsValue.mid(0, nIndex) + "," + qsValue.mid(nIndex, qsValue.size() - nIndex);
                }
                else
                {
                    qsValue = qsValue.mid(0, nIndex) + " " + qsValue.mid(nIndex, qsValue.size() - nIndex);
                }
                nIndex -= nDelt;
            }
        }

        return qsValue;
    }

    QString formatDouble(double dValue, tku::EFormatFlag flag /*= tku::FNF_NONE*/, const QString& qsDefault /*= "-"*/)
    {
        if (tku::isInvalidValue(dValue) && (flag & tku::FNF_SHOW_INVALID))
        {
            return qsDefault;
        }

        r_int32 nPrecision = precisionFromFlag(flag);

        QString qsValue;
        if (tku::isLess(abs(dValue), 1e36))
        {
            if (flag & tku::FNF_PERCENTAGE)
            {
                qsValue = QString::number(dValue * 100.0, 'f', nPrecision) + QObject::tr("%");
            }
            else
            {
                if (tku::isLess(abs(dValue), 1e4))
                {
                    qsValue = QString::number(dValue, 'f', nPrecision);
                }
                else if (flag & tku::FNF_AUTO_TRIM)
                {
                    if (tku::isLess(abs(dValue), 1e8))
                    {
                        qsValue = QString::number(dValue / 1e4, 'f', nPrecision) + QObject::tr("万");
                    }
                    else
                    {
                        qsValue = QString::number(dValue / 1e8, 'f', nPrecision) + QObject::tr("亿");
                    }
                }
                else
                {
                    qsValue = QString::number(dValue, 'f', nPrecision);
                }
            }
        }
        else
        {
            qsValue = "";
        }

        if (!qsValue.isEmpty())
        {
            if (flag & tku::FNF_SEGMENTED_THREE || flag & tku::FNF_SEGMENTED_FOUR)
            {
                r_int32 nDelt = (flag & tku::FNF_SEGMENTED_THREE ? 3 : (flag & tku::FNF_SEGMENTED_FOUR) ? 4 : 1);

                r_int32 idx = qsValue.indexOf('.');
                if (idx == -1)
                {
                    idx = qsValue.length();
                }

                r_int32 nIndex = idx - nDelt;
                while (nIndex > 0 && qsValue[nIndex - 1] >= '0' && qsValue[nIndex - 1] <= '9')
                {
                    if (flag & tku::FNF_SEGMENTED_COMMA)
                    {
                        qsValue.insert(nIndex, ",");
                    }
                    else
                    {
                        qsValue.insert(nIndex, " ");
                    }
                    nIndex -= nDelt;
                }
            }
        }
        return qsValue;
    }

    QString formatDoubleSF(double dValue, tku::EFormatFlag flag /*= tku::FNF_SEGMENTED_FOUR*/)
    {
        return formatDouble(dValue, static_cast<tku::EFormatFlag>(flag | tku::FNF_SHOW_INVALID), "-");
    }

    QString formatLonglong(r_int64 llValue, tku::EFormatFlag flag /*= tku::FNF_NONE*/, const QString& qsDefault /*= "-"*/)
    {
        if (tku::isInvalidValue<r_int64>(llValue) && (flag & tku::FNF_SHOW_INVALID))
        {
            return qsDefault;
        }

        QString qsValue = QString::number(llValue);
        if (flag & tku::FNF_SEGMENTED_THREE || flag & tku::FNF_SEGMENTED_FOUR)
        {
            r_int32 nDelt = (flag & tku::FNF_SEGMENTED_THREE ? 3 : (flag & tku::FNF_SEGMENTED_FOUR) ? 4 : 1);

            r_int32 nIndex = qsValue.size() - nDelt;
            for (; nIndex > 0;)
            {
                if (flag & tku::FNF_SEGMENTED_THREE)
                {
                    qsValue = qsValue.mid(0, nIndex) + "," + qsValue.mid(nIndex, qsValue.size() - nIndex);
                }
                else
                {
                    qsValue = qsValue.mid(0, nIndex) + " " + qsValue.mid(nIndex, qsValue.size() - nIndex);
                }
                nIndex -= nDelt;
            }
        }
        return qsValue;
    }

    QString formatLargeNumber(double dValue, tku::EFormatFlag flag /*= tku::FNF_NONE*/, const QString& qsDefault /*= "-"*/)
    {
        if (tku::isInvalidValue(dValue))
            return (flag & tku::FNF_SHOW_INVALID) ? qsDefault : QString();

        r_int32 nPrecision = precisionFromFlag(flag);
        if (dValue >= 1e8)
            return QString::number(dValue / 1e8, 'f', nPrecision) + QStringLiteral("亿");
        if (dValue >= 1e4)
            return QString::number(dValue / 1e4, 'f', nPrecision) + QStringLiteral("万");
        return QString::number(dValue, 'f', nPrecision);
    }

    QRect centerRect(const QRect& rt, r_int32 nWidth, r_int32 nHeight)
    {
        r_int32 x = rt.left() + (rt.width() - nWidth) / 2;
        r_int32 y = rt.top() + (rt.height() - nHeight) / 2;
        return QRect(x, y, nWidth, nHeight);
    }

    double distance(QPoint p1, QPoint p2)
    {
        return std::sqrt((p1.x() - p2.x()) * (p1.x() - p2.x()) + (p1.y() - p2.y()) * (p1.y() - p2.y()));
    }

    void limitWidth(QString& qsText, const QFont& fnt, r_int32 nWidth, const QString& qsPostFix)
    {
        if (nWidth <= 0)
        {
            qsText = qsText.left(1) + qsPostFix;
            return;
        }

        QFontMetrics metrics(fnt);

        if (metrics.horizontalAdvance(qsText) <= nWidth)
        {
            return;
        }

        r_int32 left = 0;
        r_int32 right = qsText.size();

        while (left < right)
        {
            r_int32 mid = (left + right) / 2;

            r_int32 w = metrics.horizontalAdvance(qsText, mid) + metrics.horizontalAdvance(qsPostFix);
            if (w > nWidth)
            {
                right = mid;
            }
            else
            {
                left = mid + 1;
            }
        }

        qsText = qsText.left(qMax(1, left - 1)) + qsPostFix;
    }

    QSize limitWidth(QVector<QStaticTextQtr>& texts, r_int32 nWidth, const QVector<QStaticTextQtr>& postfix)
    {
        // ---------- 1. 边界检查 ----------
        if (nWidth <= 0 || texts.isEmpty())
        {
            return QSize(0, 0);
        }

        // ---------- 2. 计算后缀尺寸 ----------
        r_int32 nPostfixWidth = 0;
        r_int32 nPostfixHeight = 0;
        for (r_int32 i = 0; i < postfix.size(); ++i)
        {
            const QStaticTextQtr& pText = postfix[i];
            if (!pText.isNull())
            {
                QSizeF sz = pText->size();
                nPostfixWidth += (r_int32)sz.width();
                if (sz.height() > nPostfixHeight)
                {
                    nPostfixHeight = (r_int32)sz.height();
                }
            }
        }

        // ---------- 3. 遍历正文 ----------
        r_int32 totalW = 0;
        r_int32 totalH = 0;
        r_int32 bestW = 0;
        r_int32 bestH = 0;

        QVector<QStaticTextQtr> visible;
        visible.reserve(texts.size() + postfix.size());

        for (r_int32 i = 0; i < texts.size(); ++i)
        {
            const QStaticTextQtr& pText = texts[i];
            if (pText.isNull())
            {
                continue;
            }

            QSizeF sz = pText->size();
            totalW += (r_int32)sz.width();
            if (sz.height() > totalH)
            {
                totalH = (r_int32)sz.height();
            }

            if (totalW > nWidth)
            {
                break;
            }

            if (totalW + nPostfixWidth <= nWidth)
            {
                bestW = totalW + nPostfixWidth;
                bestH = qMax(totalH, nPostfixHeight);
                visible.push_back(pText);
            }
        }

        // ---------- 4. 极端情况 ----------
        if (bestW == 0)
        {
            const QStaticTextQtr& pFirst = texts.first();
            if (!pFirst.isNull())
            {
                QSizeF sz = pFirst->size();
                bestW = (r_int32)sz.width();
                bestH = (r_int32)sz.height();

                visible.clear();
                visible.push_back(pFirst);
            }
        }

        // ---------- 5. 如果总宽没超出 ----------
        if (totalW <= nWidth)
        {
            return QSize(totalW, totalH);
        }

        // ---------- 6. 添加后缀 ----------
        for (r_int32 i = 0; i < postfix.size(); ++i)
        {
            const QStaticTextQtr& pText = postfix[i];
            if (!pText.isNull())
            {
                visible.push_back(pText);
            }
        }

        texts.swap(visible);
        return QSize(bestW, bestH);
    }
}
