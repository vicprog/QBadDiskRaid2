#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QStatusBar>
#include <QDateTime>
#include <sstream>
#include <string>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_connected(false)
{
    setupUi();
    setupConnections();
    
    m_refreshTimer = new QTimer(this);
    connect(m_refreshTimer, &QTimer::timeout, this, &MainWindow::onRefreshTimer);
    m_refreshTimer->start(5000); // Refresh every 5 seconds
    
    setWindowTitle("QBadDiskRaid - RAID Manager for Bad Disks");
    resize(900, 600);
}

MainWindow::~MainWindow() {
    if (m_connected) {
        m_client.disconnect();
    }
}

void MainWindow::setupUi() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    
    // Connection group
    QGroupBox* connGroup = new QGroupBox("Connection");
    QHBoxLayout* connLayout = new QHBoxLayout(connGroup);
    
    m_connectionLabel = new QLabel("Disconnected");
    m_connectionLabel->setStyleSheet("color: red; font-weight: bold;");
    m_connectBtn = new QPushButton("Connect");
    m_disconnectBtn = new QPushButton("Disconnect");
    m_disconnectBtn->setEnabled(false);
    
    connLayout->addWidget(m_connectionLabel);
    connLayout->addStretch();
    connLayout->addWidget(m_connectBtn);
    connLayout->addWidget(m_disconnectBtn);
    mainLayout->addWidget(connGroup);
    
    // Array info group
    QGroupBox* arrayGroup = new QGroupBox("Array Information");
    QFormLayout* arrayLayout = new QFormLayout(arrayGroup);
    
    m_arrayNameLabel = new QLabel("-");
    m_raidLevelLabel = new QLabel("-");
    m_capacityLabel = new QLabel("-");
    m_badSectorsLabel = new QLabel("-");
    m_healthLabel = new QLabel("-");
    m_healthLabel->setStyleSheet("font-weight: bold;");
    
    arrayLayout->addRow("Array Name:", m_arrayNameLabel);
    arrayLayout->addRow("RAID Level:", m_raidLevelLabel);
    arrayLayout->addRow("Capacity:", m_capacityLabel);
    arrayLayout->addRow("Bad Sectors:", m_badSectorsLabel);
    arrayLayout->addRow("Health:", m_healthLabel);
    mainLayout->addWidget(arrayGroup);
    
    // Disk table
    QGroupBox* diskGroup = new QGroupBox("Disks");
    QVBoxLayout* diskLayout = new QVBoxLayout(diskGroup);
    
    m_diskTable = new QTableWidget();
    m_diskTable->setColumnCount(6);
    m_diskTable->setHorizontalHeaderLabels(
        {"ID", "Device", "Size (sectors)", "State", "Bad Sectors", "Bad Blocks"});
    m_diskTable->horizontalHeader()->setStretchLastSection(true);
    m_diskTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_diskTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    diskLayout->addWidget(m_diskTable);
    
    // Disk action buttons
    QHBoxLayout* diskBtnLayout = new QHBoxLayout();
    m_addDiskBtn = new QPushButton("Add Disk");
    m_removeDiskBtn = new QPushButton("Remove Disk");
    m_scanDiskBtn = new QPushButton("Scan for Bad Blocks");
    m_refreshBtn = new QPushButton("Refresh");
    
    m_addDiskBtn->setEnabled(false);
    m_removeDiskBtn->setEnabled(false);
    m_scanDiskBtn->setEnabled(false);
    m_refreshBtn->setEnabled(false);
    
    diskBtnLayout->addWidget(m_addDiskBtn);
    diskBtnLayout->addWidget(m_removeDiskBtn);
    diskBtnLayout->addWidget(m_scanDiskBtn);
    diskBtnLayout->addStretch();
    diskBtnLayout->addWidget(m_refreshBtn);
    diskLayout->addLayout(diskBtnLayout);
    
    mainLayout->addWidget(diskGroup);
    
    // Create array button
    m_createArrayBtn = new QPushButton("Create New Array");
    m_createArrayBtn->setEnabled(false);
    mainLayout->addWidget(m_createArrayBtn);
    
    // Log area
    QGroupBox* logGroup = new QGroupBox("Activity Log");
    QVBoxLayout* logLayout = new QVBoxLayout(logGroup);
    m_logEdit = new QTextEdit();
    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumHeight(150);
    logLayout->addWidget(m_logEdit);
    mainLayout->addWidget(logGroup);
    
    // Status bar
    m_statusLabel = new QLabel("Ready");
    statusBar()->addWidget(m_statusLabel);
}

void MainWindow::setupConnections() {
    connect(m_connectBtn, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(m_disconnectBtn, &QPushButton::clicked, this, &MainWindow::onDisconnectClicked);
    connect(m_addDiskBtn, &QPushButton::clicked, this, &MainWindow::onAddDiskClicked);
    connect(m_removeDiskBtn, &QPushButton::clicked, this, &MainWindow::onRemoveDiskClicked);
    connect(m_scanDiskBtn, &QPushButton::clicked, this, &MainWindow::onScanDiskClicked);
    connect(m_refreshBtn, &QPushButton::clicked, this, &MainWindow::onRefreshClicked);
    connect(m_createArrayBtn, &QPushButton::clicked, this, &MainWindow::onCreateArrayClicked);
}

void MainWindow::onConnectClicked() {
    bool ok;
    QString host = QInputDialog::getText(this, "Connect", "Host:", 
                                          QLineEdit::Normal, "localhost", &ok);
    if (!ok) return;
    
    QString portStr = QInputDialog::getText(this, "Connect", "Port:",
                                             QLineEdit::Normal, "9527", &ok);
    if (!ok) return;
    
    uint16_t port = static_cast<uint16_t>(portStr.toUInt());
    
    if (m_client.connect(host.toStdString(), port)) {
        m_connected = true;
        m_connectionLabel->setText("Connected to " + host + ":" + portStr);
        m_connectionLabel->setStyleSheet("color: green; font-weight: bold;");
        
        m_connectBtn->setEnabled(false);
        m_disconnectBtn->setEnabled(true);
        m_addDiskBtn->setEnabled(true);
        m_removeDiskBtn->setEnabled(true);
        m_scanDiskBtn->setEnabled(true);
        m_refreshBtn->setEnabled(true);
        m_createArrayBtn->setEnabled(true);
        
        appendLog("Connected to " + host + ":" + portStr);
        updateStatus();
    } else {
        QMessageBox::critical(this, "Connection Failed",
                             "Could not connect to " + host + ":" + portStr);
        appendLog("Connection failed to " + host + ":" + portStr);
    }
}

void MainWindow::onDisconnectClicked() {
    m_client.disconnect();
    m_connected = false;
    
    m_connectionLabel->setText("Disconnected");
    m_connectionLabel->setStyleSheet("color: red; font-weight: bold;");
    
    m_connectBtn->setEnabled(true);
    m_disconnectBtn->setEnabled(false);
    m_addDiskBtn->setEnabled(false);
    m_removeDiskBtn->setEnabled(false);
    m_scanDiskBtn->setEnabled(false);
    m_refreshBtn->setEnabled(false);
    m_createArrayBtn->setEnabled(false);
    
    appendLog("Disconnected");
}

void MainWindow::onAddDiskClicked() {
    bool ok;
    QString devicePath = QInputDialog::getText(this, "Add Disk",
                                                "Device path (e.g., /dev/sdb):",
                                                QLineEdit::Normal, "/dev/sdb", &ok);
    if (!ok || devicePath.isEmpty()) return;
    
    baddiskraid::TcpMessage response = m_client.sendCommand(
        baddiskraid::TcpCommand::CMD_ADD_DISK);
    response.header.command = static_cast<uint32_t>(baddiskraid::TcpCommand::CMD_ADD_DISK);
    
    // Send with payload
    std::vector<uint8_t> payload(devicePath.begin(), devicePath.end());
    response = m_client.sendCommand(baddiskraid::TcpCommand::CMD_ADD_DISK, payload);
    
    if (response.header.payloadSize > 0) {
        std::string diskId(response.payload.begin(), response.payload.end());
        appendLog("Added disk: " + QString::fromStdString(diskId) + 
                  " (" + devicePath + ")");
    }
    
    updateDiskTable();
}

void MainWindow::onRemoveDiskClicked() {
    int row = m_diskTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Warning", "Please select a disk to remove");
        return;
    }
    
    QString diskId = m_diskTable->item(row, 0)->text();
    
    auto result = QMessageBox::question(this, "Confirm",
                                         "Remove disk " + diskId + "?");
    if (result != QMessageBox::Yes) return;
    
    std::vector<uint8_t> payload(diskId.begin(), diskId.end());
    m_client.sendCommand(baddiskraid::TcpCommand::CMD_REMOVE_DISK, payload);
    
    appendLog("Removed disk: " + diskId);
    updateDiskTable();
}

void MainWindow::onScanDiskClicked() {
    int row = m_diskTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Warning", "Please select a disk to scan");
        return;
    }
    
    QString diskId = m_diskTable->item(row, 0)->text();
    
    m_statusLabel->setText("Scanning disk " + diskId + "...");
    appendLog("Scanning disk: " + diskId);
    
    std::vector<uint8_t> payload(diskId.begin(), diskId.end());
    baddiskraid::TcpMessage response = m_client.sendCommand(
        baddiskraid::TcpCommand::CMD_SCAN_DISK, payload);
    
    if (response.header.payloadSize > 0) {
        std::string count(response.payload.begin(), response.payload.end());
        appendLog("Scan complete. Bad sectors found: " + QString::fromStdString(count));
    }
    
    m_statusLabel->setText("Ready");
    updateDiskTable();
}

void MainWindow::onRefreshClicked() {
    updateStatus();
    updateDiskTable();
}

void MainWindow::onCreateArrayClicked() {
    bool ok;
    QString name = QInputDialog::getText(this, "Create Array",
                                          "Array name:",
                                          QLineEdit::Normal, "myarray", &ok);
    if (!ok || name.isEmpty()) return;
    
    QStringList levels = {"RAID0", "RAID1", "RAID5", "RAID10"};
    QString level = QInputDialog::getItem(this, "Create Array",
                                           "RAID Level:", levels, 1, false, &ok);
    if (!ok) return;
    
    int levelIdx = levels.indexOf(level);
    std::string payload = name.toStdString() + "=" + std::to_string(levelIdx);
    std::vector<uint8_t> payloadVec(payload.begin(), payload.end());
    
    m_client.sendCommand(baddiskraid::TcpCommand::CMD_CREATE_ARRAY, payloadVec);
    
    appendLog("Created array: " + name + " (" + level + ")");
    updateStatus();
}

void MainWindow::onRefreshTimer() {
    if (m_connected) {
        updateStatus();
        updateDiskTable();
    }
}

void MainWindow::updateStatus() {
    if (!m_connected) return;
    
    baddiskraid::TcpMessage response = m_client.sendCommand(
        baddiskraid::TcpCommand::CMD_STATUS);
    
    if (response.payload.empty()) return;
    
    std::string payload(response.payload.begin(), response.payload.end());
    
    // Parse key=value pairs
    auto getValue = [&payload](const std::string& key) -> std::string {
        std::string search = key + "=";
        size_t pos = payload.find(search);
        if (pos == std::string::npos) return "";
        pos += search.size();
        size_t end = payload.find('\n', pos);
        if (end == std::string::npos) end = payload.size();
        return payload.substr(pos, end - pos);
    };
    
    m_arrayNameLabel->setText(QString::fromStdString(getValue("array")));
    
    std::string levelStr = getValue("level");
    if (!levelStr.empty()) {
        m_raidLevelLabel->setText("RAID" + QString::fromStdString(levelStr));
    }
    
    std::string capacity = getValue("capacity");
    if (!capacity.empty()) {
        uint64_t bytes = std::stoull(capacity);
        double gb = bytes / (1024.0 * 1024.0 * 1024.0);
        m_capacityLabel->setText(QString::number(gb, 'f', 2) + " GB");
    }
    
    m_badSectorsLabel->setText(QString::fromStdString(getValue("bad_sectors")));
    
    std::string healthy = getValue("healthy");
    if (healthy == "1") {
        m_healthLabel->setText("HEALTHY");
        m_healthLabel->setStyleSheet("color: green; font-weight: bold;");
    } else {
        m_healthLabel->setText("DEGRADED");
        m_healthLabel->setStyleSheet("color: red; font-weight: bold;");
    }
}

void MainWindow::updateDiskTable() {
    if (!m_connected) return;
    
    baddiskraid::TcpMessage response = m_client.sendCommand(
        baddiskraid::TcpCommand::CMD_GET_ALL_DISKS);
    
    if (response.payload.empty()) return;
    
    std::string payload(response.payload.begin(), response.payload.end());
    
    // Parse disk entries
    m_diskTable->setRowCount(0);
    
    std::istringstream iss(payload);
    std::string line;
    while (std::getline(iss, line)) {
        if (line.substr(0, 5) == "disk=") {
            std::string diskData = line.substr(5);
            // Parse: id,path,sectors,state,bad_sectors
            std::vector<std::string> parts;
            std::istringstream lineStream(diskData);
            std::string part;
            while (std::getline(lineStream, part, ',')) {
                parts.push_back(part);
            }
            
            if (parts.size() >= 5) {
                int row = m_diskTable->rowCount();
                m_diskTable->insertRow(row);
                m_diskTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(parts[0])));
                m_diskTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(parts[1])));
                m_diskTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(parts[2])));
                
                int state = std::stoi(parts[3]);
                QString stateStr;
                switch (state) {
                    case 0: stateStr = "Active"; break;
                    case 1: stateStr = "Degraded"; break;
                    case 2: stateStr = "Failed"; break;
                    case 3: stateStr = "Rebuilding"; break;
                    default: stateStr = "Unknown"; break;
                }
                m_diskTable->setItem(row, 3, new QTableWidgetItem(stateStr));
                m_diskTable->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(parts[4])));
                m_diskTable->setItem(row, 5, new QTableWidgetItem("-"));
            }
        }
    }
}

void MainWindow::appendLog(const QString& message) {
    QDateTime now = QDateTime::currentDateTime();
    m_logEdit->append("[" + now.toString("hh:mm:ss") + "] " + message);
}

std::string MainWindow::parseResponse(const baddiskraid::TcpMessage& response,
                                       const std::string& key) {
    std::string payload(response.payload.begin(), response.payload.end());
    std::string search = key + "=";
    size_t pos = payload.find(search);
    if (pos == std::string::npos) return "";
    pos += search.size();
    size_t end = payload.find('\n', pos);
    if (end == std::string::npos) end = payload.size();
    return payload.substr(pos, end - pos);
}
