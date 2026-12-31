#ifndef __TKC_UI_AI_AIPANELBASE_IAIPANEL_H__
#define __TKC_UI_AI_AIPANELBASE_IAIPANEL_H__

#include <QWidget/AiWidget/IAiWidgetObserver.h>
#include <QWidget/AiWidget/CAiChatView.h>
#include <QWidget/AiWidget/CAiAddModelDialog.h>
#include <Ai/AiEngine/IAiEngine.h>
#include <Env/CUserSettings.h>

namespace tkc
{
    // AI 面板基类（mixin，非 QWidget）
    // 封装 CAiChatView + IAiEngine 的公共逻辑：模型配置管理、observer 公共实现
    // 子类继承后实现 welcomeConfig() / onAiUserMessage() / onAiQuickAction()
    class IAiPanel : public tkb::IAiWidgetObserver
    {
    public:
        IAiPanel()
            : m_pAiChat(nullptr)
            , m_pAiEngine(nullptr)
            , m_nCustomApiFormat(0)
        {}

    protected:
        void setupAiChat(tkb::CAiChatView* pChat, IAiEngine* pEngine)
        {
            m_pAiChat = pChat;
            m_pAiEngine = pEngine;
            if (m_pAiEngine)
                m_pAiEngine->initialize();
            if (m_pAiChat)
                m_pAiChat->setObserver(this);
        }

    public:
        // ── IAiWidgetObserver：公共实现（模型管理，子类一般不用 override）──

        void onAiSettingsRequested() override
        {
            if (!m_pAiEngine)
                return;

            tkb::CAiAddModelDialog dlg(m_pAiChat);
            if (dlg.exec() != QDialog::Accepted)
                return;

            QString qsEndpoint = dlg.endpoint().trimmed();
            QString qsModel    = dlg.modelName().trimmed();
            QString qsApiKey   = dlg.apiKey().trimmed();
            if (qsEndpoint.isEmpty() || qsModel.isEmpty())
                return;

            m_pAiEngine->setCustomModelEx(qsEndpoint, qsModel, qsApiKey, dlg.apiFormat());
            m_pAiEngine->setModel(tkb::AI_MODEL_CUSTOM);

            QString qsDisplayName = dlg.displayName().trimmed();
            if (qsDisplayName.isEmpty())
                qsDisplayName = qsModel;

            m_qsCustomDisplayName = qsDisplayName;
            m_qsCustomEndpoint    = qsEndpoint;
            m_qsCustomModel       = qsModel;
            m_qsCustomApiKey      = qsApiKey;
            m_nCustomApiFormat    = dlg.apiFormat();

            if (m_pAiChat)
            {
                m_pAiChat->setCustomModelDisplayName(qsDisplayName);
                m_pAiChat->setCurrentModel(tkb::AI_MODEL_CUSTOM);
            }
            saveCustomModelToSettings();
        }

        void onAiEditCustomModel() override
        {
            if (!m_pAiEngine)
                return;

            tkb::CAiAddModelDialog dlg(m_pAiChat);
            dlg.setEditMode(true);
            dlg.setDisplayName(m_qsCustomDisplayName);
            dlg.setEndpoint(m_qsCustomEndpoint);
            dlg.setModelName(m_qsCustomModel);
            dlg.setApiKey(m_qsCustomApiKey);
            dlg.setApiFormat(m_nCustomApiFormat);

            if (dlg.exec() != QDialog::Accepted)
                return;

            QString qsEndpoint = dlg.endpoint().trimmed();
            QString qsModel    = dlg.modelName().trimmed();
            QString qsApiKey   = dlg.apiKey().trimmed();
            if (qsEndpoint.isEmpty() || qsModel.isEmpty())
                return;

            m_pAiEngine->setCustomModelEx(qsEndpoint, qsModel, qsApiKey, dlg.apiFormat());
            m_pAiEngine->setModel(tkb::AI_MODEL_CUSTOM);

            QString qsDisplayName = dlg.displayName().trimmed();
            if (qsDisplayName.isEmpty())
                qsDisplayName = qsModel;

            m_qsCustomDisplayName = qsDisplayName;
            m_qsCustomEndpoint    = qsEndpoint;
            m_qsCustomModel       = qsModel;
            m_qsCustomApiKey      = qsApiKey;
            m_nCustomApiFormat    = dlg.apiFormat();

            if (m_pAiChat)
            {
                m_pAiChat->setCustomModelDisplayName(qsDisplayName);
                m_pAiChat->setCurrentModel(tkb::AI_MODEL_CUSTOM);
            }
            saveCustomModelToSettings();
        }

        void onAiCustomModelDeleted() override
        {
            clearCustomModelFromSettings();
            m_qsCustomDisplayName.clear();
            m_qsCustomEndpoint.clear();
            m_qsCustomModel.clear();
            m_qsCustomApiKey.clear();
            m_nCustomApiFormat = 0;

            if (m_pAiEngine)
                m_pAiEngine->setModel(tkb::AI_MODEL_AUTO);
            if (m_pAiChat)
            {
                m_pAiChat->setCustomModelDisplayName(QString());
                m_pAiChat->setCurrentModel(tkb::AI_MODEL_AUTO);
            }
        }

        void onAiModelChanged(r_int32 nModel) override
        {
            if (m_pAiEngine)
                m_pAiEngine->setModel(nModel);

            tksc::CUserSettings* pSettings = tksc::CUserSettings::instance();
            if (pSettings)
            {
                pSettings->setInt("ai", "current_model", nModel);
                pSettings->save();
            }
        }

        void onAiClearChatRequested() override
        {
            if (m_pAiChat)
                m_pAiChat->clearMessages();
        }

        void onAiAbortRequest() override
        {
            if (m_pAiEngine)
                m_pAiEngine->abort();
        }

        void onAiCardAction(r_int32 nActionID, const QString& qsParam) override {}

    protected:
        // ── 模型配置持久化（共享 CUserSettings ai/custom 键）──
        void loadCustomModelFromSettings()
        {
            tksc::CUserSettings* pSettings = tksc::CUserSettings::instance();
            if (!pSettings)
                return;

            QString qsDisplayName = pSettings->getString("ai/custom", "display_name");
            if (qsDisplayName.isEmpty())
                return;

            m_qsCustomDisplayName = qsDisplayName;
            m_qsCustomEndpoint    = pSettings->getString("ai/custom", "endpoint");
            m_qsCustomModel       = pSettings->getString("ai/custom", "model");
            m_qsCustomApiKey      = pSettings->getString("ai/custom", "api_key");
            m_nCustomApiFormat    = pSettings->getInt("ai/custom", "api_format", 0);

            if (m_pAiEngine)
                m_pAiEngine->setCustomModelEx(m_qsCustomEndpoint, m_qsCustomModel,
                                              m_qsCustomApiKey, m_nCustomApiFormat);
            if (m_pAiChat)
            {
                m_pAiChat->setCustomModelDisplayName(m_qsCustomDisplayName);
                m_pAiChat->setCurrentModel(tkb::AI_MODEL_CUSTOM);
            }
        }

        void saveCustomModelToSettings()
        {
            tksc::CUserSettings* pSettings = tksc::CUserSettings::instance();
            if (!pSettings)
                return;

            pSettings->setString("ai/custom", "display_name", m_qsCustomDisplayName);
            pSettings->setString("ai/custom", "endpoint", m_qsCustomEndpoint);
            pSettings->setString("ai/custom", "model", m_qsCustomModel);
            pSettings->setString("ai/custom", "api_key", m_qsCustomApiKey);
            pSettings->setInt("ai/custom", "api_format", m_nCustomApiFormat);
            pSettings->save();
        }

        void clearCustomModelFromSettings()
        {
            tksc::CUserSettings* pSettings = tksc::CUserSettings::instance();
            if (!pSettings)
                return;

            pSettings->setString("ai/custom", "display_name", QString());
            pSettings->setString("ai/custom", "endpoint", QString());
            pSettings->setString("ai/custom", "model", QString());
            pSettings->setString("ai/custom", "api_key", QString());
            pSettings->setInt("ai/custom", "api_format", 0);
            pSettings->save();
        }

        void restoreCurrentModel()
        {
            tksc::CUserSettings* pSettings = tksc::CUserSettings::instance();
            if (!pSettings || !m_pAiChat || !m_pAiEngine)
                return;

            r_int32 nSavedModel = pSettings->getInt("ai", "current_model", tkb::AI_MODEL_AUTO);
            m_pAiChat->setCurrentModel(nSavedModel);
            m_pAiEngine->setModel(nSavedModel);
        }

    protected:
        tkb::CAiChatView*   m_pAiChat;
        IAiEngine*           m_pAiEngine;

        QString              m_qsCustomDisplayName;
        QString              m_qsCustomEndpoint;
        QString              m_qsCustomModel;
        QString              m_qsCustomApiKey;
        r_int32             m_nCustomApiFormat;
    };
}

#endif // __TKC_UI_AI_AIPANELBASE_IAIPANEL_H__
