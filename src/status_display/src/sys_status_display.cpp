#include <QApplication>
#include <QLabel>
#include <QString>
#include <QResizeEvent>
#include <QMetaObject>
#include <rclcpp/rclcpp.hpp>
#include "status_interfaces/msg/system_status.hpp"
#include <thread>
#include <sstream>

using SystemStatus = status_interfaces::msg::SystemStatus;

// 自定义 QLabel，支持字体随窗口大小变化
class StatusLabel : public QLabel {
    Q_OBJECT
public:
    StatusLabel(QWidget* parent = nullptr) : QLabel(parent) {
        setAlignment(Qt::AlignTop | Qt::AlignLeft);
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QFont font = this->font();
        font.setPointSize(height() / 20); // 字体随高度动态调整
        setFont(font);
        QLabel::resizeEvent(event);
    }
};

// ROS2 Node + Qt 显示
class SysStatusDisplay : public rclcpp::Node {
public:
    SysStatusDisplay(StatusLabel* label_widget)
        : Node("sys_status_display"), label(label_widget)
    {
        // 订阅 SystemStatus
        subscriber = this->create_subscription<SystemStatus>(
            "sys_status", 10,
            [this](const SystemStatus::SharedPtr msg) {
                // 保证线程安全更新 QLabel
                QMetaObject::invokeMethod(label, [this, msg]() {
                    label->setText(get_qstr_from_msg(msg));
                });
            });

        // 初始显示空消息
        label->setText(get_qstr_from_msg(std::make_shared<SystemStatus>()));
    }

private:
    rclcpp::Subscription<SystemStatus>::SharedPtr subscriber;
    StatusLabel* label;

    QString get_qstr_from_msg(const SystemStatus::SharedPtr msg) {
        std::stringstream ss;
        ss << "=========系统状态显示=========\n"
           << "数据时间\t: " << msg->stamp.sec << " s\n"
           << "主机名称\t: " << msg->host_name << "\n"
           << "CPU 使用率\t: " << msg->cpu_percent << " %\n"
           << "内存使用率\t: " << msg->memory_percent << " %\n"
           << "内存总大小\t: " << msg->memory_available << " MB\n"
           << "网络发送总量\t: " << msg->net_sent << " MB\n"
           << "网络接收总量\t: " << msg->net_recv << " MB\n"
           << "===========================";
        return QString::fromStdString(ss.str());
    }
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);

    QApplication app(argc, argv);

    // 创建自定义 QLabel
    StatusLabel label;
    label.resize(600, 400);
    label.show();

    // 创建 ROS2 Node
    auto node = std::make_shared<SysStatusDisplay>(&label);

    // 在子线程 spin ROS2
    std::thread spin_thread([node]() {
        rclcpp::spin(node);
    });

    // GUI 主线程
    int ret = app.exec();

    // 关闭 ROS2
    rclcpp::shutdown();
    spin_thread.join();

    return ret;
}

#include "sys_status_display.moc"
