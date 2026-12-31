#include "CSettingPanelManager.h"
#include "CSettingSidebar.h"
#include "CSettingView.h"
#include "CSettingPageBase.h"
#include "CSettingEditorPage.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>
#include <QWidget/BaseWidget/CPushButton.h>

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
            if (nSenderID >= ID_CAT_GENERAL && nSenderID <= ID_CAT_EDITOR)
            {
                r_int32 nIndex = nSenderID - ID_CAT_GENERAL;
                impl->m_pSidebar->selectCategory(nIndex);
                impl->m_pStackedWidget->setCurrentIndex(nIndex);

                // 切页 → 新页 reloadStaging()（丢弃旧页未应用的修改）
                QWidget* pCur = impl->m_pStackedWidget->currentWidget();
                CSettingView* pView = qobject_cast<CSettingView*>(pCur);
                if (pView)
                {
                    pView->reloadStaging();
                }
                else
                {
                    CSettingPageBase* pPage = dynamic_cast<CSettingPageBase*>(pCur);
                    if (pPage) pPage->reloadStaging();
                }

                return true;
            }
        }
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CSettingPanelManager::createUi()
    {
        setBackgroundColor(tkb::CLR_WIDGET_Normal);

        // 主容器：水平布局 → 侧栏 + 内容
        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pMainLayout->setSpacing(0);
        pMainLayout->setMargin(0, 0, 0, 0);

        // 左侧分类栏
        impl->m_pSidebar = new CSettingSidebar(pMainLayout);
        pMainLayout->addFixedWidget(impl->m_pSidebar, tkb::WAC_FILL);

        // 右侧内容：垂直布局 → 页面区 + 底部应用按钮
        tkb::CWidgetList* pContentLayout = new tkb::CWidgetList(Qt::Vertical, pMainLayout);
        pContentLayout->setSpacing(0);
        pContentLayout->setMargin(0, 0, 0, 0);

        impl->m_pStackedWidget = new tkb::CStackedWidget(pContentLayout);
        impl->m_pStackedWidget->setBackgroundColor(tkb::CLR_WIDGET_Normal);
        impl->m_pStackedWidget->addWidget(new CSettingView(SETTING_PAGE_GENERAL,    impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingView(SETTING_PAGE_APPEARANCE, impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingView(SETTING_PAGE_QUOTE,      impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingView(SETTING_PAGE_TRADE,      impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingView(SETTING_PAGE_SHORTCUT,   impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingEditorPage(impl->m_pStackedWidget));
        impl->m_pStackedWidget->addWidget(new CSettingView(SETTING_PAGE_ABOUT,      impl->m_pStackedWidget));
        impl->m_pStackedWidget->setCurrentIndex(0);
        pContentLayout->addStretchWidget(impl->m_pStackedWidget, 1, tkb::WAC_FILL);

        // 底部应用按钮栏
        tkb::CWidget* pBottomBar = new tkb::CWidget("setting_bottom_bar", pContentLayout);
        pBottomBar->setBackgroundColor(tkb::CLR_BasicBase);
        pBottomBar->setFixedHeight(48);

        tkb::CWidgetList* pBottomLayout = new tkb::CWidgetList(Qt::Horizontal, pBottomBar);
        pBottomLayout->setSpacing(0);
        pBottomLayout->setMargin(16, 0, 16, 0);
        pBottomLayout->addStretchSpace(1);

        tkb::CPushButton* pApplyBtn = new tkb::CPushButton(0, pBottomBar);
        pApplyBtn->setText(QStringLiteral("应用"));
        pApplyBtn->setFixedSize(80, 32);
        pApplyBtn->setCursor(Qt::PointingHandCursor);

        // 基于 accent 色计算，降低饱和度 + 提高亮度 → 更柔和的蓝
        QColor accent = TK_CLR(tkb::CLR_Nav_Indicator);
        QColor base   = QColor::fromHslF(accent.hueF(), accent.saturationF() * 0.6, qMin(accent.lightnessF() + 0.06, 1.0));
        QColor hover  = QColor::fromHslF(base.hueF(),   base.saturationF(),       qMin(base.lightnessF() + 0.07, 1.0));
        QColor press  = QColor::fromHslF(base.hueF(),   base.saturationF(),       qMax(base.lightnessF() - 0.05, 0.0));

        pApplyBtn->setStyleSheet(QString(
            "QPushButton {"
            "  background: %1;"
            "  color: white;"
            "  border: none;"
            "  border-radius: 3px;"
            "  font-size: 13px;"
            "  font-weight: 500;"
            "}"
            "QPushButton:hover { background: %2; }"
            "QPushButton:pressed { background: %3; }"
            "QPushButton:disabled { background: gray; }")
            .arg(base.name(), hover.name(), press.name()));
        pBottomLayout->addFixedWidget(pApplyBtn, tkb::WAC_MIDDLE);
        pBottomBar->setInnerStretchWidget(pBottomLayout);
        pContentLayout->addFixedWidget(pBottomBar, tkb::WAC_FILL);

        pMainLayout->addStretchWidget(pContentLayout, 1, tkb::WAC_FILL);

        // 应用按钮 → 当前页 applySettings()
        connect(pApplyBtn, &tkb::CPushButton::clicked, this, [this]() {
            QWidget* pCur = impl->m_pStackedWidget->currentWidget();
            CSettingView* pView = qobject_cast<CSettingView*>(pCur);
            if (pView)
            {
                pView->applySettings();
            }
            else
            {
                CSettingPageBase* pPage = dynamic_cast<CSettingPageBase*>(pCur);
                if (pPage) pPage->applySettings();
            }
        });

        setInnerStretchWidget(pMainLayout);
    }

}
