#ifndef __TKB_UIBASE_AIWIDGET_CAISTREAMLABEL_H__
#define __TKB_UIBASE_AIWIDGET_CAISTREAMLABEL_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CAiStreamLabelPrivate);

    class DLL_TRANS_AIWIDGET CAiStreamLabel : public CWidget
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CAiStreamLabelPrivate, CWidget)
    public:
        CAiStreamLabel(QWidget* pParent = nullptr);
        ~CAiStreamLabel();

        void appendChunk(const QString& qsChunk);
        void finish();
        void clear();

        QString thinkingText() const;
        QString responseText() const;
        bool hasThinking() const;

    signals:
        void stockCodeClicked(const QString& qsCode);
        void flushed();

    protected:
        void paintEvent(QPaintEvent* pEvent) override;
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
    };
}
#endif // __TKB_UIBASE_AIWIDGET_CAISTREAMLABEL_H__
