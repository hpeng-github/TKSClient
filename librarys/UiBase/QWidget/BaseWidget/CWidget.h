#ifndef __TKB_LIBRARY_BASEWIDGET_CWIDGET_H__
#define __TKB_LIBRARY_BASEWIDGET_CWIDGET_H__

#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    enum EMouseEventRule
    {
        MER_IGNORE,             // 默认忽略所有鼠标事件
        MER_TRANSPORT,          // 默认向上传递鼠标事件消息，由某一个父类决定是否忽略
        MER_BLOCK,              // 默认不忽略所有鼠标事件
    };

    struct DLL_TRANS_BASEWIDGET CWidgetMouseEventParam
    {
        CWidgetMouseEventParam(QWidget* pWidget, QMouseEvent* pEvent)
            : m_pSender(pWidget)
            , m_pEvent(pEvent)
            , m_bCursorChanged(false)
            , m_bProcMouseEvent(true)
        {

        }


        bool                            m_bCursorChanged;
        bool                            m_bProcMouseEvent;
        QWidget*                        m_pSender;
        QMouseEvent*                    m_pEvent;
    };

    TK_CLS_PTR_DECL(CWidgetPrivate)

    class DLL_TRANS_BASEWIDGET CWidget : public CEventWidgetT<QWidget>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CWidgetPrivate, CEventWidgetT<QWidget>)
    public:
        CWidget(
            const QString& qsObjectName = "tk_widget",
            QWidget* parent = nullptr,
            bool bOpaquePaint = false
        );
        virtual ~CWidget();

        virtual bool setActive(bool bActive, bool bForceOnActive = false);

        EMouseEventRule mouseEventRule() const;
        void setMouseEventRule(EMouseEventRule eRule);

        void setCursorShape(Qt::CursorShape shape);

        void setBackgroundColor(tkb::EThemeColor color);
        tkb::EThemeColor backgroundColor() const;

        void setRadius(r_int32 nRadius);
        r_int32 radius() const;

    Q_SIGNALS:
        void sigActiveChanged(bool);

    protected:
        virtual void paintEvent(QPaintEvent* e)override;
        virtual void moveEvent(QMoveEvent* e)override;
        virtual void resizeEvent(QResizeEvent* e)override;

        virtual void focusOutEvent(QFocusEvent* e)override;
        virtual void mouseMoveEvent(QMouseEvent* e)override;
        virtual void mousePressEvent(QMouseEvent* e)override;
        virtual void mouseReleaseEvent(QMouseEvent* e)override;
        virtual void mouseDoubleClickEvent(QMouseEvent* e)override;

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
        virtual void resetLayout(QSize size);
    };
}
#endif