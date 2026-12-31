#ifndef __TKC_UI_HOME_CHOMEOVERVIEWPAGE_H__
#define __TKC_UI_HOME_CHOMEOVERVIEWPAGE_H__
#include "CHomePageBase.h"

class QTimer;
namespace tkb { class CToolButton; }

namespace tkc
{
    class CMarketIndexBar;
    class CMarketSegmentTable;
    class CMarketDistTable;

    class CHomeOverviewPage : public CHomePageBase
    {
    public:
        CHomeOverviewPage(QWidget* p = nullptr);
        ~CHomeOverviewPage();
    protected:
        virtual void showEvent(QShowEvent* e) override;
        virtual void hideEvent(QHideEvent* e) override;
    private:
        QTimer* m_pTimer;
        CMarketIndexBar* m_pIndexBar;
        CMarketSegmentTable* m_pSegmentTable;
        CMarketDistTable* m_pDistTable;

        // 市场类型切换 (下划线 tab 样式)
        tkb::CToolButton* m_pBtnStock;
        tkb::CToolButton* m_pBtnFuture;
        tkb::CToolButton* m_pBtnOption;

        void onSecurityDomainChanged();
        void refreshDisplay();
        void setupFutureIndices();  // 从主力合约构建期货指数条目
    };
}
#endif
