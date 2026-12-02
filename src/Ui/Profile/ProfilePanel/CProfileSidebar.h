#ifndef __TKC_UI_PROFILE_CPROFILESIDEBAR_H__
#define __TKC_UI_PROFILE_CPROFILESIDEBAR_H__
#include <QWidget/BaseWidget/CWidget.h>
namespace tkb { class CWidgetList; class CWidget; }
namespace tkc
{
    enum EProfileCatID
    {
        ID_PROFILE_ACCOUNT  = 1,
        ID_PROFILE_TRADELOG = 2,
        ID_PROFILE_FUNDFLOW = 3,
        ID_PROFILE_NOTICE   = 4,
    };
    static const r_int32 PROFILE_CAT_COUNT = 4;

    class CProfileSidebar : public tkb::CWidget
    {
    public:
        CProfileSidebar(QWidget* parent = nullptr);
        virtual ~CProfileSidebar();
        void selectCategory(r_int32 nIndex);
    protected:
        void paintEvent(QPaintEvent* e) override;
    private:
        tkb::CWidgetList* m_pLayout;
        QList<QWidget*> m_catButtons;
    };
}
#endif
