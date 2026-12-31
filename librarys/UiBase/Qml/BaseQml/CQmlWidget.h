#ifndef __TKB_LIBRARY_BASEQML_CQMLWIDGET_H__
#define __TKB_LIBRARY_BASEQML_CQMLWIDGET_H__

#include <QtQuickWidgets/QQuickWidget>
#include <QtQml/qqmlcontext.h>
#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <Qml/BaseQml/CQmlThemeContext.h>

namespace tkb
{
    /// QML 宿主控件基类。
    /// 继承 CEventWidgetT<QQuickWidget> 参与事件分发，
    /// 继承 IUiResourceHandler 响应主题切换。
    /// 子类 override qmlSource() 提供 .qml 文件 URL，
    /// override registerContext() 注册额外的 C++ → QML 上下文属性。
    class DLL_TRANS_BASEQML CQmlWidget
        : public CEventWidgetT<QQuickWidget>
        , public IUiResourceHandler
    {
        Q_OBJECT

    public:
        explicit CQmlWidget(QWidget* parent = nullptr);
        virtual ~CQmlWidget();

        /// 获取根 QML 对象（用于 connect 信号/调用 QML 函数）
        QObject* rootObject() const;

        /// 获取主题上下文（QML 中通过 theme.xxx 访问）
        CQmlThemeContext* themeContext() const;

    protected:
        /// 子类重写：返回 QML 文件 URL，如 "qrc:/ai_chat/main.qml"
        virtual QUrl qmlSource() const = 0;

        /// 子类重写：注册额外的上下文属性到 QML
        /// 在 loadQml() 之前调用，子类可在此 setContextProperty("model", m_pModel)
        virtual void registerContext(QQmlContext* ctx) { (void)ctx; }

        /// 加载 QML（在构造函数末尾或延迟调用）
        void loadQml();

        // IUiResourceHandler
        void themeChanged(EThemeMode old, EThemeMode now) override;

    private:
        CQmlThemeContext* m_pThemeCtx;
        bool              m_bLoaded;
    };
}

#endif // __TKB_LIBRARY_BASEQML_CQMLWIDGET_H__
