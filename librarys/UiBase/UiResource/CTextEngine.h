/****************************************************************************
 *  @brief  ：文本渲染引擎
 *  @author  hxp
 *  @date   : 2025.10.10
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARYS_UIRESOURCE_CTEXTENGINE_H__
#define __TKB_LIBRARYS_UIRESOURCE_CTEXTENGINE_H__

#include "CThemeDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CTextEnginePrivate);

    // 前项声明

    class CTextEngine
    {
        TK_CLS_IMPL_DECL(CTextEnginePrivate, CTextEngine);
    public:
        explicit CTextEngine();
        virtual ~CTextEngine();

        void initPostfix(const QFont& fnt);
        const r_uint64 getFontHash(const QFont& fnt);
        const QVector<QStaticTextQtr >& getPostFix() const;
        QStaticTextQtr getStaticText(const QString& qsText, const QFont& fnt);
        QStaticTextQtr getStaticText(const QString& qsText, r_uint64 uFontHash, const QFont& fnt);
        void getStaticTexts(const QString& qsText, const QFont& fnt, QVector<QStaticTextQtr>& vTexts);
        void getStaticTexts(const QString& qsText, r_uint64 fntHash, const QFont& fnt, QVector<QStaticTextQtr>& vTexts);

    private:
        void genStaticText(QStaticTextQtr txt, const QString& qsText, const QFont& fnt);

        r_uint64 fontHash(const QFont& fnt) const;
    };
}
#endif // __TKB_LIBRARYS_UIRESOURCE_CTEXTENGINE_H__