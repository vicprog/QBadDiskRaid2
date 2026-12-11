#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QTextEdit>
#include "baddiskraid/tcpprotocol.h"

namespace Ui {
class MainWindow;
}

/**
 * @brief Main window for QBadDiskRaid GUI
 * 
 * Provides a graphical interface to manage the BadDiskRaid service:
 * - View array status and health
 * - Add/remove disks
 * - Scan disks for bad blocks
 * - View bad block maps
 * - Monitor real-time status
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onConnectClicked();
    void onDisconnectClicked();
    void onAddDiskClicked();
    void onRemoveDiskClicked();
    void onScanDiskClicked();
    void onRefreshClicked();
    void onCreateArrayClicked();
    void onRefreshTimer();

private:
    void setupUi();
    void setupConnections();
    void updateStatus();
    void updateDiskTable();
    void appendLog(const QString& message);
    bool sendCommand(baddiskraid::TcpCommand cmd, 
                     const std::vector<uint8_t>& payload = {});
    std::string parseResponse(const baddiskraid::TcpMessage& response, 
                              const std::string& key);

    // Connection
    baddiskraid::TcpClient m_client;
    bool m_connected;

    // UI Elements
    QLabel* m_statusLabel;
    QLabel* m_connectionLabel;
    QPushButton* m_connectBtn;
    QPushButton* m_disconnectBtn;
    QPushButton* m_addDiskBtn;
    QPushButton* m_removeDiskBtn;
    QPushButton* m_scanDiskBtn;
    QPushButton* m_refreshBtn;
    QPushButton* m_createArrayBtn;
    QTableWidget* m_diskTable;
    QTextEdit* m_logEdit;
    QLabel* m_arrayNameLabel;
    QLabel* m_raidLevelLabel;
    QLabel* m_capacityLabel;
    QLabel* m_badSectorsLabel;
    QLabel* m_healthLabel;
    QTimer* m_refreshTimer;
};

#endif // MAINWINDOW_H
