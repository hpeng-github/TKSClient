#ifndef __TKC_UI_TOOLS_CTOOLSPAGEBASE_H__
#define __TKC_UI_TOOLS_CTOOLSPAGEBASE_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    class CWidgetList;
}

namespace tkc
{
    class CToolsPageBase : public tkb::CWidget
    {
    public:
        CToolsPageBase(const QString& name, const QString& title, QWidget* parent = nullptr);
        virtual ~CToolsPageBase();

    protected:
        tkb::CWidgetList* m_pLayout;

        void addRow(const QString& label, QWidget* pControl);
        void addDataRow(const QStringList& columns);
        void addHeaderRow(const QStringList& columns);
        void addCard(const QString& title, const QString& value, const QColor& color);
        void addSpacing(r_int32 nSpace);
    };
}

#endif
