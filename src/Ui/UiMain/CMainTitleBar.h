/**
 *  @file    CMainTitleBar.h
 *  @brief   主窗口标题栏类定义 - QML 实现
 *  @author  hxp
 *  @since   2024-01-01
 *
 *  重构说明（2026-12-21）：
 *    - 由 CWidget（QPainter 自绘）重构为 CQmlWidget（QML 声明式渲染）
 *    - 按钮点击事件由 QML → CTitleBarModel → C++ signals 处理
 *    - 拖拽区鼠标事件忽略，由父窗口 CCustomWindow 处理窗口拖动
 */

#ifndef __TKC_UI_UIMAIN_CMAINTITLEBAR_H__
#define __TKC_UI_UIMAIN_CMAINTITLEBAR_H__

#include <Qml/BaseQml/CQmlWidget.h>

namespace tkc
{

    /************************************************************************/
    /* CTitleBarModel — 暴露标题栏交互到 QML                                */
    /************************************************************************/
    class DLL_TRANS_UIMAIN CTitleBarModel : public QObject
    {
        Q_OBJECT

    public:
        /** 按钮标识 */
        enum EButtonID
        {
            Btn_Menu  = 0,
            Btn_Min   = 1,
            Btn_Max   = 2,
            Btn_Close = 3,
        };
        Q_ENUM(EButtonID)

        explicit CTitleBarModel(QObject* pParent = nullptr);
        ~CTitleBarModel();

        /** QML 点击回调（Q_INVOKABLE 供 QML 调用） */
        Q_INVOKABLE void onButtonClicked(r_int32 nButtonID);

        /** QML 拖拽区按下回调 — C++ 端忽略事件让父窗口处理拖动 */
        Q_INVOKABLE void onDragPressed();

        /** 返回带主题着色的图标 data URL（供 QML Image 使用） */
        Q_INVOKABLE QString iconUrl(const QString& qsIconPath, bool bHover) const;

        /** 返回带指定颜色着色的图标 data URL（供 QML Image 使用） */
        Q_INVOKABLE QString iconUrlColored(const QString& qsIconPath, const QString& qsColorHex) const;

    signals:
        void menuClicked();
        void minClicked();
        void maxClicked();
        void closeClicked();
        void dragPressed();
    };

    /************************************************************************/
    /* CMainTitleBar — QML 标题栏宿主控件                                   */
    /************************************************************************/
    class DLL_TRANS_UIMAIN CMainTitleBar : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        explicit CMainTitleBar(QWidget* pParent = nullptr);
        virtual ~CMainTitleBar();

    signals:
        void menuClicked();
        void minClicked();
        void maxClicked();
        void closeClicked();

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;

    private:
        CTitleBarModel*      m_pTitleModel;

        // 按钮区域检测（C++ 直接处理点击，不依赖 QML MouseArea）
        enum EHitArea { Hit_None, Hit_Menu, Hit_Min, Hit_Max, Hit_Close, Hit_Drag };
        EHitArea hitTest(const QPoint& pos) const;
    }; // class CMainTitleBar
} // namespace tkc

#endif // __TKC_UI_UIMAIN_CMAINTITLEBAR_H__
