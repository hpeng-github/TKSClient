#ifndef __TKC_UI_PROFILE_CPROFILEPAGEBASE_H__
#define __TKC_UI_PROFILE_CPROFILEPAGEBASE_H__
#include <QWidget/BaseWidget/CWidget.h>
namespace tkb { class CWidgetList; }
namespace tkc
{
    class CProfilePageBase : public tkb::CWidget
    {
    public:
        CProfilePageBase(const QString& name, const QString& title, QWidget* parent = nullptr);
        virtual ~CProfilePageBase();
    protected:
        tkb::CWidgetList* m_pLayout;
        void addCard(const QString& title, const QString& value, const QColor& color);
        void addDataRow(const QStringList& columns);
        void addHeaderRow(const QStringList& columns);
        void addSpacing(r_int32 nSpace);
    };
}
#endif
