/**
 *  @file    CMainTitleBar.cpp
 *  @brief   顶部标题栏实现 - QML 声明式渲染
 *  @author  hxp
 *  @since   2022-09-10
 *
 *  重构说明（2026-12-21）：
 *    - 由 QPainter 自绘改为 QML 声明式渲染
 *    - 按钮点击通过 CTitleBarModel → signals 转发到 CMainWindow
 *    - 拖拽区鼠标按下事件忽略，由父窗口 CCustomWindow 处理窗口拖动
 *    - 布局：[菜单] [Logo] [应用名] [拖拽区] [最小化] [最大化] [关闭]
 */

#include "CMainTitleBar.h"
#include <UiResource/CThemeManager.h>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* class CTitleBarModel                                                 */
    /************************************************************************/
    CTitleBarModel::CTitleBarModel(QObject* pParent)
        : QObject(pParent)
    {
    }

    CTitleBarModel::~CTitleBarModel()
    {
    }

    void CTitleBarModel::onButtonClicked(r_int32 nButtonID)
    {
        switch (nButtonID)
        {
        case Btn_Menu:
            emit menuClicked();
            break;
        case Btn_Min:
            emit minClicked();
            break;
        case Btn_Max:
            emit maxClicked();
            break;
        case Btn_Close:
            emit closeClicked();
            break;
        default:
            break;
        }
    }

    void CTitleBarModel::onDragPressed()
    {
        emit dragPressed();
    }

    QString CTitleBarModel::iconUrl(const QString& qsIconPath, bool bHover) const
    {
        if (qsIconPath.isEmpty())
            return QStringLiteral("");

        // qrc:/ 转换为 :/ 文件路径
        QString qsFilePath = qsIconPath;
        qsFilePath.replace(QStringLiteral("qrc:"), QStringLiteral(":"));

        // 用 CThemeManager 渲染带色 pixmap（与导航栏图标同一套着色机制）
        tkb::EThemeColor eColor = bHover ? CLR_TXT_DetailsNormal : CLR_TXT_Normal;
        const QPixmap* pPixmap = tkb::CThemeManager::instance()->getSvgPixmap(qsFilePath, eColor);
        if (!pPixmap || pPixmap->isNull())
            return QStringLiteral("");

        // 转 data URL（缩放到 64x64，QML 端再按 iconSize 缩放显示）
        QByteArray baData;
        QBuffer buffer(&baData);
        buffer.open(QIODevice::WriteOnly);
        pPixmap->scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(&buffer, "PNG");
        return QStringLiteral("data:image/png;base64,%1").arg(QString::fromLatin1(baData.toBase64()));
    }

    QString CTitleBarModel::iconUrlColored(const QString& qsIconPath, const QString& qsColorHex) const
    {
        if (qsIconPath.isEmpty())
            return QStringLiteral("");

        QString qsFilePath = qsIconPath;
        qsFilePath.replace(QStringLiteral("qrc:"), QStringLiteral(":"));

        QColor color(qsColorHex);
        if (!color.isValid())
            return QStringLiteral("");

        const QPixmap* pPixmap = tkb::CThemeManager::instance()->getSvgPixmap(qsFilePath, color);
        if (!pPixmap || pPixmap->isNull())
            return QStringLiteral("");

        QByteArray baData;
        QBuffer buffer(&baData);
        buffer.open(QIODevice::WriteOnly);
        pPixmap->scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(&buffer, "PNG");
        return QStringLiteral("data:image/png;base64,%1").arg(QString::fromLatin1(baData.toBase64()));
    }

    /************************************************************************/
    /* class CMainTitleBar                                                  */
    /************************************************************************/
    CMainTitleBar::CMainTitleBar(QWidget* pParent)
        : CQmlWidget(pParent)
        , m_pTitleModel(nullptr)
    {
        setObjectName(QStringLiteral("main_title_bar"));
        setFixedHeight(48);
        setAttribute(Qt::WA_TransparentForMouseEvents, false);

        m_pTitleModel = new CTitleBarModel(this);

        // 模型信号 → CMainTitleBar 信号转发
        connect(m_pTitleModel, &CTitleBarModel::menuClicked,  this, &CMainTitleBar::menuClicked);
        connect(m_pTitleModel, &CTitleBarModel::minClicked,   this, &CMainTitleBar::minClicked);
        connect(m_pTitleModel, &CTitleBarModel::maxClicked,   this, &CMainTitleBar::maxClicked);
        connect(m_pTitleModel, &CTitleBarModel::closeClicked, this, &CMainTitleBar::closeClicked);

        loadQml();
    }

    CMainTitleBar::~CMainTitleBar()
    {
    }

    QUrl CMainTitleBar::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/uimain/qml/MainTitleBarView.qml"));
    }

    void CMainTitleBar::registerContext(QQmlContext* ctx)
    {
        static QString fontName;
        if (fontName.isEmpty())
        {
            QString fontPath = QApplication::applicationDirPath() + "/jason_handwriting.ttf";
            int fontId = QFontDatabase::addApplicationFont(fontPath);
            if (fontId >= 0)
                fontName = QFontDatabase::applicationFontFamilies(fontId).value(0);
        }
        ctx->setContextProperty(QStringLiteral("titleModel"), m_pTitleModel);
        ctx->setContextProperty(QStringLiteral("artFontName"), fontName);
    }

    CMainTitleBar::EHitArea CMainTitleBar::hitTest(const QPoint& pos) const
    {
        int w = width();
        int btnW = 46;  // winBtnWidth
        int btnH = 32;  // winBtnHeight (贴上边缘)

        // 右侧三个按钮仅在顶部 btnH 范围内生效
        if (pos.y() < btnH)
        {
            if (pos.x() >= w - btnW && pos.x() < w)
                return Hit_Close;
            if (pos.x() >= w - btnW * 2 && pos.x() < w - btnW)
                return Hit_Max;
            if (pos.x() >= w - btnW * 3 && pos.x() < w - btnW * 2)
                return Hit_Min;
        }

        // 左侧菜单按钮（QML: x=8, width=36, 居中）
        if (pos.x() >= 8 && pos.x() < 8 + 36)
            return Hit_Menu;

        // 中间为拖拽区
        return Hit_Drag;
    }

    void CMainTitleBar::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() != Qt::LeftButton)
        {
            e->ignore();
            return;
        }

        EHitArea area = hitTest(e->pos());
        switch (area)
        {
        case Hit_Menu:
            m_pTitleModel->onButtonClicked(CTitleBarModel::Btn_Menu);
            e->accept();
            break;
        case Hit_Min:
            m_pTitleModel->onButtonClicked(CTitleBarModel::Btn_Min);
            e->accept();
            break;
        case Hit_Max:
            m_pTitleModel->onButtonClicked(CTitleBarModel::Btn_Max);
            e->accept();
            break;
        case Hit_Close:
            m_pTitleModel->onButtonClicked(CTitleBarModel::Btn_Close);
            e->accept();
            break;
        case Hit_Drag:
            m_pTitleModel->onDragPressed();
            e->ignore();  // 让父窗口处理拖动
            break;
        default:
            e->ignore();
            break;
        }
    }

    void CMainTitleBar::mouseReleaseEvent(QMouseEvent* e)
    {
        e->ignore();
    }

} // namespace tkc
