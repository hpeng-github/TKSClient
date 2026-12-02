#include "CTextEngine.h"

namespace tkb
{
    /************************************************************************/
    /* class CTextEnginePrivate                                             */
    /************************************************************************/
    class CTextEnginePrivate
    {
    public:
        CTextEnginePrivate(CTextEngine* _this)
            : impl(_this)
        {

        }

        CTextEngine*                                                        impl;
        QHash<QFont, r_uint64>                                              m_fonts;
        QVector<QStaticTextQtr >                               m_postfix;
        QHash<r_uint64, QHash<QString, QStaticTextQtr > >      m_texts;
    };


    /************************************************************************/
    /* class CTextEngine                                                    */
    /************************************************************************/
    CTextEngine::CTextEngine()
    {
        impl = boost::make_shared<CTextEnginePrivate>(this);
    }

    CTextEngine::~CTextEngine()
    {

    }

    void CTextEngine::initPostfix(const QFont& fnt)
    {
        for (r_int32 i = 0; i < 3; ++i)
        {
            QStaticTextQtr pText = QStaticTextQtr::create();
            genStaticText(pText, ".", fnt);
            impl->m_postfix.push_back(pText);
        }
    }

    const r_uint64 CTextEngine::getFontHash(const QFont& fnt)
    {
        return fontHash(fnt);
    }

    const QVector<QStaticTextQtr>& CTextEngine::getPostFix() const
    {
        return impl->m_postfix;
    }

    QStaticTextQtr CTextEngine::getStaticText(const QString& qsText, const QFont& fnt)
    {
        const r_uint64 uFontHash = fontHash(fnt);
        return getStaticText(qsText, uFontHash, fnt);
    }

    QStaticTextQtr CTextEngine::getStaticText(const QString& qsText, r_uint64 uFontHash, const QFont& fnt)
    {
        QHash<QString, QStaticTextQtr >& textMap = impl->m_texts[uFontHash];
        QHash<QString, QStaticTextQtr >::iterator iter = textMap.find(qsText);

        if (textMap.end() != iter)
        {
            return iter.value();
        }

        // 创建新的 QStaticText
        QStaticTextQtr pText = QStaticTextQtr::create();
        genStaticText(pText, qsText, fnt);

        iter = textMap.insert(qsText, pText);
        return iter.value();
    }

    void CTextEngine::getStaticTexts(const QString& qsText, const QFont& fnt, QVector<QStaticTextQtr>& vTexts)
    {
        const r_uint64 fntHash = fontHash(fnt);
        getStaticTexts(qsText, fntHash, fnt, vTexts);
    }

    void CTextEngine::getStaticTexts(const QString& qsText, r_uint64 fntHash, const QFont& fnt, QVector<QStaticTextQtr>& vTexts)
    {
        vTexts.reserve(qsText.size());
        for (QString::const_iterator cIter = qsText.begin(); cIter != qsText.end(); ++cIter)
        {
            QStaticTextQtr pText = getStaticText(*cIter, fntHash, fnt);
            vTexts.push_back(pText);
        }
    }

    void CTextEngine::genStaticText(QStaticTextQtr txt, const QString& qsText, const QFont& fnt)
    {
        txt->setText(qsText);
        txt->prepare(QTransform(), fnt);
        txt->setPerformanceHint(QStaticText::AggressiveCaching);
        txt->setTextFormat(Qt::PlainText);
    }

    r_uint64 CTextEngine::fontHash(const QFont& fnt) const
    {
        QHash<QFont, r_uint64>::iterator iter = impl->m_fonts.find(fnt);
        if (impl->m_fonts.end() != iter)
        {
            return iter.value();
        }

        r_uint64 uHash = qHash(fnt);
        impl->m_fonts.insert(fnt, uHash);
        return uHash;
    }

}