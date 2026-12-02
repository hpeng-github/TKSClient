/****************************************************************************
 *  @brief  ：常规tab页
 *  @author  hxp
 *  @date   : 2025.03.17
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CGENERALTABCONTROL_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CGENERALTABCONTROL_H__

#include <utils_ui/commonDef.h>
#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CGeneralTabPagePrivate);
    TK_CLS_PTR_DECL(CGeneralTabControlPrivate);

    /**
     * 单个tab页
     */
    class DLL_TRANS_CUSTOMWIDGET CGeneralTabPage : public CWidget
    {
        TK_CLS_IMPL_DECL(CGeneralTabPagePrivate, CWidget);
    public:
        explicit CGeneralTabPage(EAligns aligns, QWidget* parent = nullptr);
        virtual ~CGeneralTabPage();

        void setWidget(QWidget* pWidget);
        QWidget* widget();

        void setID(r_int32 nID);
        r_int32 id() const;

        void moveTab(r_int32 nLeft);
        r_int32 tabLeft() const;

        void setText(const QString& qsText);
        void setTextColor(tkb::EThemeColor color);
        void setHeaderSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace);
        void setWidgetSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace);

        r_int32 tabWidth() const;
        r_int32 tabHeight() const;

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resetLayout(QSize size) override;

        QRect getTabHeaderRect() const;
    };


    /**
     * tab页切换
     */
    class DLL_TRANS_CUSTOMWIDGET CGeneralTabControl : public CWidget
    {
        TK_CLS_IMPL_DECL(CGeneralTabControlPrivate, CWidget);
    public:
        explicit CGeneralTabControl(QWidget* parent = nullptr);
        ~CGeneralTabControl();

        void addTabPage(CGeneralTabPage* pPage);
        void insertTabPage(r_int32 idx, CGeneralTabPage* pPage);
        void removeTabPage(r_int32 idx);
        void removeTabPage(CGeneralTabPage* pPage);

        void setCurrentTab(r_int32 idx);
        void setTabHeaderSpace(r_int32 nSpace);
        void setHeaderSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace);
        void setWidgetSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace);

        r_int32 count();
        r_int32 index();
        CGeneralTabPage* page(r_int32 idx);
        CGeneralTabPage* createPage(const QString& qsName, QWidget* pWidget, r_int32 nHSpace = 12, r_int32 nVSpace = 6);

    protected:
        virtual void resetLayout(QSize sz) override;

        void resetTabHeader();
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CGENERALTABCONTROL_H__

