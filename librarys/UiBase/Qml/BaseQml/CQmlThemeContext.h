#ifndef __TKB_LIBRARY_BASEQML_CQMLTHEMECONTEXT_H__
#define __TKB_LIBRARY_BASEQML_CQMLTHEMECONTEXT_H__

#include <QtCore/qobject.h>
#include <QtCore/qhash.h>
#include <QtGui/qcolor.h>
#include <QtGui/qfont.h>
#include <UiResource/CThemeDef.h>

namespace tkb
{
    /// 主题桥接：暴露 CThemeManager 的颜色/字体/深浅模式到 QML 上下文。
    /// QML 端通过 context property "theme" 访问，绑定自动响应主题切换。
    class DLL_TRANS_BASEQML CQmlThemeContext : public QObject
    {
        Q_OBJECT
        Q_PROPERTY(bool isDark READ isDark NOTIFY themeChanged)
        Q_PROPERTY(int fontPx READ fontPx NOTIFY themeChanged)
        Q_PROPERTY(QStringList colorNames READ colorNames NOTIFY themeChanged)

    public:
        explicit CQmlThemeContext(QObject* parent = nullptr);
        ~CQmlThemeContext();

        /// 深色模式
        bool isDark() const;

        /// 正文字体像素大小
        int fontPx() const;

        /// 所有可用的颜色枚举名（QML 端可遍历）
        QStringList colorNames() const;

        /// QML 调用: theme.color("CLR_TXT_Normal") → "#E5E5E5"
        Q_INVOKABLE QString color(const QString& name) const;

        /// QML 调用: theme.font("FNT_Normal") → QFont
        Q_INVOKABLE QFont font(const QString& name) const;

        /// 强制深色模式（用于嵌入固定深色面板的 QML，如 K 线内的 AI 助手）
        void setForceDark(bool bForceDark);
        bool forceDark() const;

        /// 刷新所有缓存值，发 themeChanged 信号
        void refresh();

    signals:
        void themeChanged();

    private:
        bool                 m_bDark;
        bool                 m_bForceDark;
        int                  m_nFontPx;
        QHash<QString, QColor> m_colorCache;

        void buildColorCache();
    };
}

#endif // __TKB_LIBRARY_BASEQML_CQMLTHEMECONTEXT_H__
