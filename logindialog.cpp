#include "logindialog.h"
#include "ui_logindialog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTimer>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::LoginDialog)
    , m_avatarId(0)
{
    setupUi();
    setupConnections();
    if (!loadSavedNickname()) {
        generateRandomNickname();
    }
}

LoginDialog::~LoginDialog()
{
    delete m_ui;
}

QString LoginDialog::nickname() const
{
    return m_ui->nicknameEdit->text().trimmed();
}

int LoginDialog::avatarId() const
{
    return m_avatarId;
}

QString LoginDialog::savedNickname()
{
    QFile file(nicknameFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }

    QXmlStreamReader reader(&file);
    QString name;

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && reader.name() == QStringLiteral("nickname")) {
            name = reader.readElementText().trimmed();
            break;
        }
    }

    file.close();

    if (reader.hasError()) {
        return QString();
    }

    return name;
}

int LoginDialog::savedAvatarId()
{
    QFile file(nicknameFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return -1;
    }

    QXmlStreamReader reader(&file);
    int avatarId = -1;

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && reader.name() == QStringLiteral("avatarId")) {
            bool ok = false;
            avatarId = reader.readElementText().trimmed().toInt(&ok);
            if (!ok) {
                avatarId = -1;
            }
            break;
        }
    }

    file.close();

    if (reader.hasError()) {
        return -1;
    }

    return avatarId;
}

QString LoginDialog::nicknameFilePath()
{
    QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (basePath.isEmpty()) {
        basePath = QDir::currentPath();
    }

    return QDir(basePath).filePath(QStringLiteral("player_profile.xml"));
}

void LoginDialog::setupUi()
{
    m_ui->setupUi(this);
    setModal(true);
}

void LoginDialog::setupConnections()
{
    connect(m_ui->randomButton, &QPushButton::clicked, this, &LoginDialog::generateRandomNickname);
    connect(m_ui->saveButton, &QPushButton::clicked, this, &LoginDialog::saveNickname);
    connect(m_ui->loginButton, &QPushButton::clicked, this, &LoginDialog::acceptLogin);
    connect(m_ui->nicknameEdit, &QLineEdit::returnPressed, this, &LoginDialog::acceptLogin);
}

void LoginDialog::generateRandomNickname()
{
    m_ui->nicknameEdit->setText(createRandomNickname());
    m_avatarId = createRandomAvatarId();
    m_ui->nicknameEdit->setFocus();
    m_ui->nicknameEdit->setCursorPosition(m_ui->nicknameEdit->text().length());
}

void LoginDialog::saveNickname()
{
    QString name = nickname();
    if (name.isEmpty()) {
        QMessageBox::warning(this,
                             QStringLiteral("昵称为空"),
                             QStringLiteral("请先选择或输入一个个人昵称。"));
        return;
    }

    QString filePath = nicknameFilePath();
    QDir dir(QFileInfo(filePath).absolutePath());
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        QMessageBox::warning(this,
                             QStringLiteral("保存失败"),
                             QStringLiteral("无法创建本地保存目录。"));
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this,
                             QStringLiteral("保存失败"),
                             QStringLiteral("无法写入昵称文件。"));
        return;
    }

    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.writeStartDocument();
    writer.writeStartElement(QStringLiteral("player"));
    writer.writeTextElement(QStringLiteral("nickname"), name);
    writer.writeTextElement(QStringLiteral("avatarId"), QString::number(m_avatarId));
    writer.writeEndElement();
    writer.writeEndDocument();
    file.close();

    QMessageBox *messageBox = new QMessageBox(QMessageBox::Information,
                                              QStringLiteral("保存成功"),
                                              QStringLiteral("昵称已保存到本地。"),
                                              QMessageBox::NoButton,
                                              this);
    messageBox->setAttribute(Qt::WA_DeleteOnClose, true);
    messageBox->setStyleSheet(styleSheet());
    QTimer::singleShot(700, messageBox, &QMessageBox::accept);
    messageBox->show();
}

void LoginDialog::acceptLogin()
{
    if (nickname().isEmpty()) {
        QMessageBox::warning(this,
                             QStringLiteral("昵称为空"),
                             QStringLiteral("请先选择或输入一个个人昵称。"));
        return;
    }

    accept();
}

bool LoginDialog::loadSavedNickname()
{
    QString name = savedNickname();
    if (name.isEmpty()) {
        return false;
    }

    m_ui->nicknameEdit->setText(name);
    m_ui->nicknameEdit->selectAll();
    m_ui->nicknameEdit->setFocus();
    m_avatarId = savedAvatarId();
    if (m_avatarId < 0) {
        m_avatarId = createRandomAvatarId();
    }
    return true;
}

QString LoginDialog::createRandomNickname() const
{
    static const char *ADJECTIVES[] = {
        "沉稳",
        "暴躁",
        "文静",
        "机敏",
        "洒脱",
        "冷静",
        "热血",
        "谨慎",
        "灵巧",
        "从容",
        "果断",
        "温和",
        "豪爽",
        "内敛",
        "敏锐",
        "迟钝",
        "勇敢",
        "胆小",
        "狡黠",
        "认真",
        "散漫",
        "孤傲",
        "谦逊",
        "乐观",
        "悲观",
        "急躁",
        "稳健",
        "浪漫",
        "执着",
        "慵懒",
        "可靠"
    };
    static const char *NAMES[] = {
        "周伯通",
        "李跳跳",
        "郑守约",
        "赵无极",
        "钱小满",
        "孙若水",
        "吴长风",
        "陈青山",
        "林知秋",
        "何不语",
        "许临渊",
        "唐明月",
        "苏小鱼",
        "顾长安",
        "沈星河",
        "陆远",
        "白鹿",
        "南宫问雪",
        "欧阳小满",
        "司马青衫",
        "上官飞鸿",
        "夏侯知命",
        "诸葛不亮",
        "东方既白",
        "西门吹灯",
        "北堂墨",
        "叶孤城",
        "花满楼",
        "令狐冲",
        "任盈盈",
        "段誉",
        "乔峰",
        "虚竹",
        "郭靖",
        "黄蓉",
        "杨过",
        "小龙女",
        "张无忌",
        "赵敏",
        "周芷若",
        "韦小宝",
        "阿珂",
        "程灵素",
        "胡斐",
        "苗若兰",
        "狄云",
        "水笙",
        "石破天",
        "阿秀",
        "袁承志",
        "温青青",
        "陈家洛",
        "霍青桐",
        "李寻欢",
        "阿飞",
        "楚留香",
        "陆小凤",
        "西门吹雪",
        "花无缺",
        "小鱼儿",
        "邀月",
        "怜星",
        "萧十一郎",
        "沈璧君",
        "傅红雪",
        "叶开",
        "丁鹏",
        "青青",
        "江小白",
        "林半夏",
        "赵铁柱",
        "钱多多",
        "孙悟饭",
        "吴小刀",
        "郑开心",
        "王不留行",
        "李慢慢",
        "陈二狗",
        "秦不悔",
        "韩立",
        "萧炎",
        "林动",
        "牧尘",
        "唐三",
        "小舞",
        "宁荣荣",
        "朱竹清",
        "叶修",
        "苏沐橙",
        "黄少天",
        "喻文州",
        "周泽楷",
        "王杰希",
        "张佳乐",
        "方锐",
        "包荣兴",
        "罗辑",
        "魏琛",
        "安文逸",
        "莫凡",
        "唐柔",
        "乔一帆",
        "高英杰",
        "卢瀚文",
        "邱非",
        "宋奇英",
        "白展堂",
        "佟湘玉",
        "郭芙蓉",
        "吕秀才",
        "祝无双",
        "李鹏飞"
    };
    static const int ADJECTIVE_COUNT = sizeof(ADJECTIVES) / sizeof(ADJECTIVES[0]);
    static const int NAME_COUNT = sizeof(NAMES) / sizeof(NAMES[0]);

    int adjectiveIndex = QRandomGenerator::global()->bounded(ADJECTIVE_COUNT);
    int nameIndex = QRandomGenerator::global()->bounded(NAME_COUNT);

    return QStringLiteral("%1的%2")
        .arg(QString::fromUtf8(ADJECTIVES[adjectiveIndex]))
        .arg(QString::fromUtf8(NAMES[nameIndex]));
}

int LoginDialog::createRandomAvatarId() const
{
    static const int AVATAR_COUNT = 12;
    return QRandomGenerator::global()->bounded(AVATAR_COUNT);
}
