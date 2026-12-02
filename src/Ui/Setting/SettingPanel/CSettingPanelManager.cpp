#include "CSettingPanelManager.h"
#include "CSettingSidebar.h"
#include "CSettingGeneralPage.h"
#include "CSettingAppearancePage.h"
#include "CSettingQuotePage.h"
#include "CSettingTradePage.h"
#include "CSettingShortcutPage.h"
#include "CSettingAboutPage.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <UiEvent/eventDef.h>

namespace tkc
{
    class CSettingPanelManagerPrivate
    {
    public:
        CSettingPanelManagerPrivate(CSettingPanelManager* _this)
            : impl(_this)
            , m_pSidebar(nullptr)
            , m_pStackedWidget(nullptr)
        {
        }

        CSettingPanelManager*                       impl;
        CSettingSidebar*                            m_pSidebar;
        tkb::CStackedWidget*                        m_pStackedWidget;
    };

    /************************************************************************/
    /* class CSettingPanelManager                                           */
    /************************************************************************/
    CSettingPanelManager::CSettingPanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CSettingPanelManagerPrivate>(this);
        createUi();
    }

    CSettingPanelManager::~CSettingPanelManager()
    {
    }

    bool CSettingPanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            if (nSenderID >= ID_CAT_GENERAL && nSenderID <= ID_CAT_ABOUT)
            {
                r_int32 nIndex = nSenderID - ID_CAT_GENERAL;
                impl->m_pSidebar->selectCategory(nIndex);
                impl->m_pStackedWidget->setCurrentIndex(nIndex);
                return true;
            }
        }
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CSettingPanelManager::createUi()
    {
        // 主容器：水平布局 → 侧栏 + 内容
        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pMainLayout->setSpacing(0);
        pMainLayout->setMargin(0, 0, 0, 0);

        // 左侧分类栏
        impl->m_pSidebar = new CSettingSidebar(pMainLayout);
        pMainLayout->addFixedWidget(impl->m_pSidebar, tkb::WAC_FILL);

        // 右侧内容：CStackedWidget
        impl->m_pStackedWidget = new tkb::CStackedWidget(pMainLayout);
        impl->m_pStackedWidget->addWidget(new CSettingGeneralPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingAppearancePage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingQuotePage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingTradePage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingShortcutPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingAboutPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->setCurrentIndex(0);
        pMainLayout->addStretchWidget(impl->m_pStackedWidget, 1, tkb::WAC_FILL);

        setInnerStretchWidget(pMainLayout);
    }

}
