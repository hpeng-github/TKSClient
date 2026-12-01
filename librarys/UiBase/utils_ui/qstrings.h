/****************************************************************************
 *  @brief  ：QString辅助类
 *  @author  hxp
 *  @date   : 2025.09.12
 *  @notices：
 *     - 1.0：支持 QString 哈希
 ****************************************************************************/

#ifndef __TKU_UTILS_UI_QSTRINGS_H__
#define __TKU_UTILS_UI_QSTRINGS_H__

#include <utils/Func/strings.h>

namespace tkb
{
    static inline uint64_t hash(const QString& s, uint64_t seed = FNV_OFFSET_BASIS)
    {
        QByteArray ba = s.toUtf8(); // UTF-8 一致性
        return hash_fnv1a(ba.data(), ba.size(), seed);
    }

    static inline QString sToQs(const string& s)
    {
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
        return QString::fromUtf8(s.data(), s.size());
#else
        static QTextCodec* pCodec = QTextCodec::codecForName("System");
        return pCodec ? pCodec->toUnicode(s.data(), s.size()) : QString::fromLatin1(s.data(), s.size());
#endif
    }

    static inline QString sToTr(const string& s)
    {
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
        // 直接在 UTF-8 基础上进行翻译
        return QObject::tr(QString::fromUtf8(s.data(), s.size()).toUtf8().constData());
#else
        static QTextCodec* pCodec = QTextCodec::codecForName("System");
        QString qs = pCodec ? pCodec->toUnicode(s.data(), s.size()) : QString::fromLatin1(s.data(), s.size());
        return QObject::tr(qs.toLocal8Bit().constData());
#endif
    }

    static inline string qsToS(const QString& qs)
    {
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
        QByteArray utf8 = qs.toUtf8();
        return string(utf8.constData(), utf8.size());
#else
        QByteArray local = qs.toLocal8Bit();
        return string(local.constData(), local.size());
#endif
    }

}
#endif // __TKU_UTILS_UI_QSTRINGS_H__