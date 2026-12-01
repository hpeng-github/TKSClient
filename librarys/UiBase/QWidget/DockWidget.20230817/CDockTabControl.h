#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKTABCONTROL_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKTABCONTROL_H__

#include <QWidget/BaseWidget/CFrame.h>

namespace LKB
{
    // 前项声明
    class CDockTabPage;

    class DLL_TRANS_DOCKWIDGET CDockTabControl : public CFrame
    {
        Q_OBJECT
    public:
        CDockTabControl(QWidget* parent = NULL);
        virtual ~CDockTabControl();

        void removeTabPage(CDockTabPage* pPage);
        void insertTabPage(int nIndex, CDockTabPage* pPage);

        int currentIndex() const;
        void setCurrentIndex(int nIndex);
        void setTabControlActive(bool bActive);

        int count() const;
        CDockTabPage* tabPage(int nIndex) const;

    protected:
        virtual bool handleEvent(int nEventID, int nSenderID, int nIntParam, QString qsParam, void* pParam) override;

        void createUi();
        void updateTabs();

        int                                       m_nCurrentTab;
        bool                                      m_bActivate;
        QBoxLayout*                               m_pLayout;
    };
}
#endif