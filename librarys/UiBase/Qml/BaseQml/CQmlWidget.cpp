#include "CQmlWidget.h"
#include <UiResource/CThemeManager.h>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

namespace tkb
{
    CQmlWidget::CQmlWidget(QWidget* parent)
        : CEventWidgetT<QQuickWidget>(parent)
        , IUiResourceHandler()
        , m_pThemeCtx(nullptr)
        , m_bLoaded(false)
    {
        // 禁用 QML 磁盘缓存, 确保开发时 QML 改动即时生效
        qputenv("QML_DISABLE_DISK_CACHE", "1");

        // 全局默认使用原生文字渲染（在 QML 加载前设置），避免每个 Text/TextField 单独写 renderType
        // 默认 QtRendering(距离场) 在小字号下明显发虚, 需要动态/缩放文字的文件自行显式覆盖
        QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering);

        setAttribute(Qt::WA_OpaquePaintEvent);
        setResizeMode(QQuickWidget::SizeRootObjectToView);

        // 关闭场景图持久化：隐藏时由 QQuickWidget::hideEvent 走标准 invalidateRenderControl 流程，
        // 在渲染上下文仍有效时销毁场景图节点，避免退出析构阶段访问已释放的渲染上下文
        if (QQuickWindow* pQuickWindow = quickWindow())
            pQuickWindow->setPersistentSceneGraph(false);

        // 创建主题上下文，注册为 QML context property "theme"
        m_pThemeCtx = new CQmlThemeContext(this);
        rootContext()->setContextProperty(QStringLiteral("theme"), m_pThemeCtx);
    }

    CQmlWidget::~CQmlWidget()
    {
        // 兜底：销毁前若仍可见，触发一次标准隐藏流程清理场景图节点
        if (isVisible())
            hide();
    }

    void CQmlWidget::loadQml()
    {
        if (m_bLoaded)
            return;

        // 子类先注册额外的上下文属性
        registerContext(rootContext());

        // 加载 QML 文件
        setSource(qmlSource());

        // 检查加载错误
        const auto& errs = QQuickWidget::errors();
        if (!errs.isEmpty())
        {
            for (const auto& e : errs)
                qWarning() << "[CQmlWidget] QML error:" << e.toString();
        }

        m_bLoaded = true;
    }

    QObject* CQmlWidget::rootObject() const
    {
        QQuickItem* item = QQuickWidget::rootObject();
        return item;
    }

    CQmlThemeContext* CQmlWidget::themeContext() const
    {
        return m_pThemeCtx;
    }

    void CQmlWidget::themeChanged(EThemeMode old, EThemeMode now)
    {
        (void)old;
        (void)now;
        // 通知 QML 端主题已变更，所有 binding 自动刷新
        if (m_pThemeCtx)
            m_pThemeCtx->refresh();
    }
}
