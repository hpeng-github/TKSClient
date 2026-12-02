#include "CStrategyPanelManager.h"
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    class CStrategyPanelManagerPrivate
    {
    public:
        CStrategyPanelManagerPrivate(CStrategyPanelManager* _this)
            : impl(_this)
        {
        }


        CStrategyPanelManager*                         impl;
    };

    /************************************************************************/
    /* class CStrategyPanelManager                                          */
    /************************************************************************/
    CStrategyPanelManager::CStrategyPanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
    {
        impl = boost::make_shared<CStrategyPanelManagerPrivate>(this);

        createUi();
    }

    CStrategyPanelManager::~CStrategyPanelManager()
    {

    }

    bool CStrategyPanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CStrategyPanelManager::createUi()
    {
        // 可滚动内容区
        QScrollArea* pScroll = new QScrollArea(this);
        pScroll->setWidgetResizable(true);
        pScroll->setFrameShape(QFrame::NoFrame);
        pScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        tkb::CWidget* pContent = new tkb::CWidget("strategy_content", pScroll);
        pContent->setBackgroundColor(tkb::CLR_WIDGET_Normal);

        QVBoxLayout* pMainLayout = new QVBoxLayout(pContent);
        pMainLayout->setSpacing(20);
        pMainLayout->setContentsMargins(32, 24, 32, 24);

        // 1. 标题区
        {
            tkb::CWidget* pHeader = new tkb::CWidget("strategy_header", pContent);
            pHeader->setBackgroundColor(tkb::CLR_BasicBase);
            pHeader->setRadius(8);

            QHBoxLayout* pHeaderLayout = new QHBoxLayout(pHeader);
            pHeaderLayout->setSpacing(12);
            pHeaderLayout->setContentsMargins(24, 16, 24, 16);

            tkb::CLabel* pTitle = new tkb::CLabel("策略管理", pHeader);
            QFont titleFont = pTitle->font();
            titleFont.setPointSize(18);
            titleFont.setBold(true);
            pTitle->setFont(titleFont);
            pHeaderLayout->addWidget(pTitle);

            pHeaderLayout->addStretch();

            tkb::CLabel* pHint = new tkb::CLabel("策略回测 · 实盘监控 · 参数优化", pHeader);
            QFont hintFont = pHint->font();
            hintFont.setPointSize(10);
            pHint->setFont(hintFont);
            pHeaderLayout->addWidget(pHint);

            pMainLayout->addWidget(pHeader);
        }

        // 2. 策略概览卡片
        {
            tkb::CWidget* pSection = new tkb::CWidget("strategy_overview", pContent);
            QVBoxLayout* pSectionLayout = new QVBoxLayout(pSection);
            pSectionLayout->setSpacing(12);
            pSectionLayout->setContentsMargins(0, 0, 0, 0);

            tkb::CLabel* pSectionTitle = new tkb::CLabel("运行中策略", pSection);
            QFont sectionFont = pSectionTitle->font();
            sectionFont.setPointSize(14);
            sectionFont.setBold(true);
            pSectionTitle->setFont(sectionFont);
            pSectionLayout->addWidget(pSectionTitle);

            // 占位策略卡片
            struct StrategyInfo { QString qsName; QString qsStatus; QString qsReturn; bool bUp; };
            const StrategyInfo strategies[] = {
                { "双均线交叉", "运行中", "+12.5%", true },
                { "RSI 反转", "运行中", "-3.2%", false },
                { "布林带突破", "已停止", "+8.7%", true },
                { "动量加速", "运行中", "+5.4%", true },
            };

            QGridLayout* pGrid = new QGridLayout();
            pGrid->setSpacing(12);
            for (r_int32 i = 0; i < 4; ++i)
            {
                const StrategyInfo& s = strategies[i];
                tkb::CWidget* pCard = new tkb::CWidget("strategy_card", pSection);
                pCard->setBackgroundColor(tkb::CLR_BasicBase);
                pCard->setRadius(8);

                QVBoxLayout* pCardLayout = new QVBoxLayout(pCard);
                pCardLayout->setSpacing(6);
                pCardLayout->setContentsMargins(16, 12, 16, 12);

                tkb::CLabel* pName = new tkb::CLabel(s.qsName, pCard);
                QFont nameFont = pName->font();
                nameFont.setBold(true);
                pName->setFont(nameFont);
                pCardLayout->addWidget(pName);

                tkb::CLabel* pStatus = new tkb::CLabel(s.qsStatus, pCard);
                QFont statusFont = pStatus->font();
                statusFont.setPointSize(9);
                pStatus->setFont(statusFont);
                pCardLayout->addWidget(pStatus);

                tkb::CLabel* pReturn = new tkb::CLabel(s.qsReturn, pCard);
                QFont retFont = pReturn->font();
                retFont.setPointSize(14);
                retFont.setBold(true);
                pReturn->setFont(retFont);
                QColor retColor = s.bUp ? TK_CLR(tkb::CLR_Price_Up) : TK_CLR(tkb::CLR_Price_Down);
                pReturn->setStyleSheet(QString("color: %1;").arg(retColor.name()));
                pCardLayout->addWidget(pReturn);

                r_int32 row = i / 2;
                r_int32 col = i % 2;
                pGrid->addWidget(pCard, row, col);
            }
            pSectionLayout->addLayout(pGrid);

            pMainLayout->addWidget(pSection);
        }

        pMainLayout->addStretch();

        pScroll->setWidget(pContent);
        setInnerStretchWidget(pScroll);
    }

}
