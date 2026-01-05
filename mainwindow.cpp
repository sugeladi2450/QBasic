#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QDebug>
#include <QInputDialog>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <cmath>

const QString INDENT = "&nbsp;&nbsp;&nbsp;&nbsp;";  //缩进

// EvaluationContext: 管理程序运行时的变量状态
void EvaluationContext::setValue(QString var, int value) {
    vars[var] = value;
}

int EvaluationContext::getValue(QString var) {
    return vars.value(var, 0);
}

bool EvaluationContext::isDefined(QString var) {
    return vars.contains(var);
}

// 统计变量使用次数
void EvaluationContext::incrementUsage(QString var) {
    varUsageCounts[var]++;
}

int EvaluationContext::getUsage(QString var) {
    return varUsageCounts.value(var, 0);
}

void EvaluationContext::clear() {
    vars.clear();
    varUsageCounts.clear();
}

//表达式抽象语法树节点

ConstantExp::ConstantExp(int val) : value(val) {}
int ConstantExp::eval(EvaluationContext &) { return value; }
ExpressionType ConstantExp::type() { return CONSTANT; }
QString ConstantExp::toString() { return QString::number(value); }
void ConstantExp::printTree(QString &html, int level) {
    QString indent = QString("&nbsp;").repeated(level * 4);
    html += indent + QString::number(value) + "<br>";
}

IdentifierExp::IdentifierExp(QString n) : name(n) {}
int IdentifierExp::eval(EvaluationContext &ctx) {
    if (!ctx.isDefined(name)) throw std::runtime_error("Variable not defined: " + name.toStdString());
    ctx.incrementUsage(name);
    return ctx.getValue(name);
}
ExpressionType IdentifierExp::type() { return IDENTIFIER; }
QString IdentifierExp::toString() { return name; }
void IdentifierExp::printTree(QString &html, int level) {
    QString indent = QString("&nbsp;").repeated(level * 4);
    html += indent + name + "<br>";
}

// 处理二元运算
CompoundExp::CompoundExp(Expression *l, QString o, Expression *r) : op(o), lhs(l), rhs(r) {}
CompoundExp::~CompoundExp() { delete lhs; delete rhs; }
int CompoundExp::eval(EvaluationContext &ctx) {
    int l = lhs->eval(ctx); // 递归计算左子树
    int r = rhs->eval(ctx); // 递归计算右子树
    if (op == "+") return l + r;
    if (op == "-") return l - r;
    if (op == "*") return l * r;
    if (op == "/") {
        if (r == 0) throw std::runtime_error("Division by zero");
        return l / r;
    }
    if (op == "**") return static_cast<int>(std::pow(l, r)); // 幂运算
    if (op == ">") return l > r;
    if (op == "<") return l < r;
    if (op == "=") return l == r;
    return 0;
}

ExpressionType CompoundExp::type() { return COMPOUND; }
QString CompoundExp::toString() { return op; }
void CompoundExp::printTree(QString &html, int level) {
    QString indent = QString("&nbsp;").repeated(level * 4);
    html += indent + op + "<br>";
    if (lhs) lhs->printTree(html, level + 1);
    if (rhs) rhs->printTree(html, level + 1);
}

// 语句节点

RemStmt::RemStmt(QString c) : comment(c) {}
void RemStmt::execute(EvaluationContext &, int &, QString &) {
    executionCount++; // 仅增加执行计数，不做其他操作
}
void RemStmt::printTree(QString &html, QString prefix, EvaluationContext &) {
    html += prefix + " REM " + QString::number(executionCount) + "<br>";
    html += INDENT + comment + "<br>";
}

LetStmt::LetStmt(QString v, Expression *e) : var(v), exp(e) {}
LetStmt::~LetStmt() { delete exp; }
void LetStmt::execute(EvaluationContext &ctx, int &, QString &) {
    executionCount++;
    ctx.setValue(var, exp->eval(ctx)); // 计算表达式并赋值给变量
}
void LetStmt::printTree(QString &html, QString prefix, EvaluationContext &ctx) {
    html += prefix + " LET = " + QString::number(executionCount) + "<br>";
    html += INDENT + var + " " + QString::number(ctx.getUsage(var)) + "<br>";
    exp->printTree(html, 1);
}

PrintStmt::PrintStmt(Expression *e) : exp(e) {}
PrintStmt::~PrintStmt() { delete exp; }
void PrintStmt::execute(EvaluationContext &ctx, int &, QString &output) {
    executionCount++;
    output = QString::number(exp->eval(ctx)); // 计算结果并写入output供UI显示
}
void PrintStmt::printTree(QString &html, QString prefix, EvaluationContext &) {
    html += prefix + " PRINT " + QString::number(executionCount) + "<br>";
    exp->printTree(html, 1);
}

EndStmt::EndStmt() {}
void EndStmt::execute(EvaluationContext &, int &nextLine, QString &) {
    executionCount++;
    nextLine = -1; // 设置为 -1 表示程序终止
}
void EndStmt::printTree(QString &html, QString prefix, EvaluationContext &) {
    html += prefix + " END " + QString::number(executionCount) + "<br>";
}

GotoStmt::GotoStmt(int target) : targetLine(target) {}
void GotoStmt::execute(EvaluationContext &, int &nextLine, QString &) {
    executionCount++;
    nextLine = targetLine; // 改变程序计数器，跳转到指定行
}
void GotoStmt::printTree(QString &html, QString prefix, EvaluationContext &) {
    html += prefix + " GOTO " + QString::number(executionCount) + "<br>";
    html += INDENT + QString::number(targetLine) + "<br>";
}

IfStmt::IfStmt(Expression *l, QString o, Expression *r, int t)
    : lhs(l), rhs(r), op(o), targetLine(t), trueCount(0), falseCount(0) {}
IfStmt::~IfStmt() { delete lhs; delete rhs; }

void IfStmt::resetCount() {
    executionCount = 0;
    trueCount = 0;
    falseCount = 0;
}

void IfStmt::execute(EvaluationContext &ctx, int &nextLine, QString &) {
    executionCount++;
    int l = lhs->eval(ctx);
    int r = rhs->eval(ctx);
    bool result = false;
    if (op == "=") result = (l == r);
    else if (op == ">") result = (l > r);
    else if (op == "<") result = (l < r);

    if (result) {
        trueCount++;
        nextLine = targetLine; // 条件成立，跳转
    } else {
        falseCount++; // 条件不成立，继续下一行
    }
}
void IfStmt::printTree(QString &html, QString prefix, EvaluationContext &) {
    html += prefix + " IF THEN " + QString::number(trueCount) + " " + QString::number(falseCount) + "<br>";
    lhs->printTree(html, 1);
    html += INDENT + op.toHtmlEscaped() + "<br>";
    rhs->printTree(html, 1);
    html += INDENT + QString::number(targetLine) + "<br>";
}


InputStmt::InputStmt(QString v) : var(v) {}
void InputStmt::execute(EvaluationContext &ctx, int &, QString &) {
    executionCount++;
    bool ok;
    // 弹出输入框阻塞等待用户输入
    int val = QInputDialog::getInt(nullptr, "Input Required",
                                   " ? " + var,
                                   0, -2147483647, 2147483647, 1, &ok);
    if (ok) ctx.setValue(var, val);
    else ctx.setValue(var, 0);
}
void InputStmt::printTree(QString &html, QString prefix, EvaluationContext &) {
    html += prefix + " INPUT " + QString::number(executionCount) + "<br>";
    html += INDENT + var + "<br>";
}

// 检查变量名是否合法
bool MainWindow::isValidIdentifier(QString name) {
    static QStringList keywords = {"REM", "LET", "PRINT", "INPUT", "GOTO", "IF", "END", "THEN", "RUN", "LOAD", "CLEAR", "LIST", "QUIT"};
    if (keywords.contains(name.toUpper())) return false;
    QRegularExpression regex("^[a-zA-Z][a-zA-Z0-9]*$");
    QRegularExpressionMatch match = regex.match(name);
    return match.hasMatch();
}

// 分词器：将字符串行拆分为 Token列表，处理运算符和多字符符号
QStringList tokenize(QString line) {
    QStringList tokens;
    QString current;
    for (int i = 0; i < line.length(); ++i) {
        QChar c = line[i];
        if (c.isSpace()) {
            if (!current.isEmpty()) { tokens.append(current); current.clear(); }
        } else if (QString("+-*/()=<>&").contains(c)) {
            if (!current.isEmpty()) { tokens.append(current); current.clear(); }
            // 特殊处理 ** 幂运算符
            if (c == '*' && i + 1 < line.length() && line[i+1] == '*') {
                tokens.append("**");
                i++;
            } else {
                tokens.append(QString(c));
            }
        } else {
            current.append(c);
        }
    }
    if (!current.isEmpty()) tokens.append(current);
    return tokens;
}

// 递归下降解析器

Expression* MainWindow::parseExpression(QStringList &tokens) {
    Expression *lhs = parseTerm(tokens);
    while (!tokens.isEmpty() && (tokens.first() == "+" || tokens.first() == "-")) {
        QString op = tokens.takeFirst();
        Expression *rhs = parseTerm(tokens);
        lhs = new CompoundExp(lhs, op, rhs);
    }
    return lhs;
}

Expression* MainWindow::parseTerm(QStringList &tokens) {
    Expression *lhs = parseExponent(tokens);
    while (!tokens.isEmpty() && (tokens.first() == "*" || tokens.first() == "/")) {
        QString op = tokens.takeFirst();
        Expression *rhs = parseExponent(tokens);
        lhs = new CompoundExp(lhs, op, rhs);
    }
    return lhs;
}

// 解析幂运算 (右结合性)
Expression* MainWindow::parseExponent(QStringList &tokens) {
    Expression *lhs = parseFactor(tokens);
    if (!tokens.isEmpty() && tokens.first() == "**") {
        QString op = tokens.takeFirst();
        Expression *rhs = parseExponent(tokens); // 递归调用自身以支持右结合
        lhs = new CompoundExp(lhs, op, rhs);
    }
    return lhs;
}

Expression* MainWindow::parseFactor(QStringList &tokens) {
    if (tokens.isEmpty()) throw std::runtime_error("Unexpected end");
    QString token = tokens.takeFirst();
    bool isNum;
    int val = token.toInt(&isNum);

    if (isNum) return new ConstantExp(val);

    if (token == "(") {
        Expression *exp = parseExpression(tokens);
        if (tokens.isEmpty() || tokens.takeFirst() != ")") throw std::runtime_error("Missing )");
        return exp;
    }
    if (token == "-") { // 处理负号
        Expression *rhs = parseFactor(tokens);
        return new CompoundExp(new ConstantExp(0), "-", rhs);
    }
    return new IdentifierExp(token);
}

// 语句解析工厂：根据首个 Token 创建对应的语句对象
Statement* MainWindow::parseStatement(QString line) {
    QStringList tokens = tokenize(line);
    if (tokens.isEmpty()) return nullptr;
    QString cmd = tokens.takeFirst().toUpper();

    if (cmd == "REM") {
        return new RemStmt(line.mid(line.indexOf("REM") + 3).trimmed());
    }
    else if (cmd == "LET") {
        if (tokens.size() < 2 || tokens[1] != "=") throw std::runtime_error("Invalid LET syntax");
        QString var = tokens[0];
        if (!isValidIdentifier(var)) throw std::runtime_error("Invalid identifier: " + var.toStdString());
        tokens.takeFirst(); tokens.takeFirst();
        return new LetStmt(var, parseExpression(tokens));
    }
    else if (cmd == "PRINT") {
        return new PrintStmt(parseExpression(tokens));
    }
    else if (cmd == "END") {
        return new EndStmt();
    }
    else if (cmd == "GOTO") {
        if (tokens.isEmpty()) throw std::runtime_error("GOTO missing target");
        return new GotoStmt(tokens[0].toInt());
    }
    else if (cmd == "IF") {
        int thenIndex = -1;
        // 寻找 THEN 关键字的位置
        for(int i=0; i<tokens.size(); ++i) if(tokens[i].toUpper() == "THEN") { thenIndex = i; break; }
        if (thenIndex == -1) throw std::runtime_error("IF missing THEN");

        int opIndex = -1;
        QString op;
        // 寻找比较操作符
        for(int i=0; i<thenIndex; ++i) if (QString("=><").contains(tokens[i])) { opIndex = i; op = tokens[i]; break; }
        if (opIndex == -1) throw std::runtime_error("IF missing operator");

        QStringList lhsTokens = tokens.mid(0, opIndex);
        QStringList rhsTokens = tokens.mid(opIndex + 1, thenIndex - opIndex - 1);
        int target = tokens[thenIndex+1].toInt();
        return new IfStmt(parseExpression(lhsTokens), op, parseExpression(rhsTokens), target);
    }
    else if (cmd == "INPUT") {
        if (tokens.isEmpty()) throw std::runtime_error("INPUT missing variable");
        QString var = tokens[0];
        if (!isValidIdentifier(var)) throw std::runtime_error("Invalid identifier: " + var.toStdString());
        return new InputStmt(var);
    }
    else if (cmd == "LIST") {
        return nullptr;
    }

    throw std::runtime_error("Unknown command: " + cmd.toStdString());
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);
    ui->CodeDisplay->clear();
    ui->treeDisplay->clear();
    ui->textBrowser->clear();
    clearProgram();
}

MainWindow::~MainWindow() {
    clearProgram();
    delete ui;
}

// 清除当前程序内存和 UI
void MainWindow::clearProgram() {
    programCode.clear();
    for(auto stmt : programStmts) delete stmt;
    programStmts.clear();
    context.clear();
    updateCodeDisplay();
    updateTreeDisplay();
    ui->textBrowser->clear();
}

// 解析并存储单行代码。如果解析失败，会弹出警告。
void MainWindow::parseAndStoreLine(int lineNum, QString codeBody) {
    try {
        Statement* stmt = parseStatement(codeBody);
        if (stmt) {
            // 如果行号已存在，先删除旧对象，防止内存泄漏
            if (programStmts.contains(lineNum)) delete programStmts[lineNum];
            programStmts[lineNum] = stmt;
            programCode[lineNum] = codeBody;
        }
    } catch (std::exception &e) {
        QMessageBox::warning(this, "Syntax Error", e.what());
    }
}

// 处理命令行输入 (支持 RUN/LOAD 等命令以及行号编辑)
void MainWindow::on_cmdLineEdit_editingFinished() {
    QString cmd = ui->cmdLineEdit->text().trimmed();
    if (cmd.isEmpty()) return;
    ui->cmdLineEdit->clear();

    bool isNum;
    int lineNum = cmd.split(" ")[0].toInt(&isNum);

    if (isNum) {
        if (lineNum <= 0 || lineNum > 1000000) {
            QMessageBox::warning(this, "Error", "Line number must be between 1 and 1000000.");
            return;
        }
        if (cmd.split(" ").size() == 1) {
            if (programStmts.contains(lineNum)) {
                delete programStmts[lineNum];
                programStmts.remove(lineNum);
                programCode.remove(lineNum);
            }
        } else {
            parseAndStoreLine(lineNum, cmd.mid(cmd.indexOf(" ") + 1));
        }
        updateCodeDisplay();
        updateTreeDisplay();
    } else {
        QString upperCmd = cmd.toUpper();
        if (upperCmd == "RUN") runProgram();
        else if (upperCmd == "CLEAR") clearProgram();
        else if (upperCmd == "LOAD") on_btnLoadCode_clicked();
        else if (upperCmd == "LIST") { }
        else if (upperCmd == "QUIT") QApplication::quit();
        else if (upperCmd == "HELP") ui->textBrowser->append("Commands: RUN, CLEAR, LOAD, or [LineNum] [Code]");
    }
}

void MainWindow::updateCodeDisplay() {
    ui->CodeDisplay->clear();
    QMapIterator<int, QString> i(programCode);
    while (i.hasNext()) { i.next(); ui->CodeDisplay->append(QString::number(i.key()) + " " + i.value()); }
}

void MainWindow::updateTreeDisplay() {
    ui->treeDisplay->clear();
    QString html = "";

    QMapIterator<int, Statement*> i(programStmts);
    while (i.hasNext()) {
        i.next();
        QString prefix = QString::number(i.key());
        i.value()->printTree(html, prefix, context);
    }
    ui->treeDisplay->setHtml(html);
}

void MainWindow::runProgram() {
    ui->textBrowser->clear();
    context.clear();

    // 重置所有语句的计数器
    for(auto stmt : programStmts) {
        stmt->resetCount();
    }

    if (programCode.isEmpty()) return;

    int pc = programCode.firstKey();
    int steps = 0;
    const int MAX_STEPS = 1000000; // 防止无限循环卡死界面

    try {
        while (programStmts.contains(pc)) {
            if (steps++ > MAX_STEPS) throw std::runtime_error("Program terminated: Infinite loop?");

            Statement* stmt = programStmts[pc];
            int nextLine = 0; // 0 表示继续下一行，-1 表示 END
            QString output;

            stmt->execute(context, nextLine, output);

            if (!output.isEmpty()) ui->textBrowser->append(output);

            if (nextLine == -1) break; // END
            else if (nextLine > 0) {
                // GOTO 或 IF 跳转
                if (!programStmts.contains(nextLine)) throw std::runtime_error("GOTO target not found: " + std::to_string(nextLine));
                pc = nextLine;
            } else {
                // 顺序执行：在 Map 中查找下一个 Key
                QMap<int, Statement*>::iterator it = programStmts.find(pc);
                it++;
                if (it == programStmts.end()) break;
                pc = it.key();
            }
        }
    } catch (std::exception &e) {
        ui->textBrowser->append("Runtime Error: " + QString(e.what()));
    }
    updateTreeDisplay();
}

void MainWindow::on_btnLoadCode_clicked() {
    QString fileName = QFileDialog::getOpenFileName(this, "Load Basic File", "", "Text Files (*.txt);;All Files (*)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "Cannot open file.");
        return;
    }

    clearProgram();

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        bool isNum;
        int lineNum = line.split(" ")[0].toInt(&isNum);
        if (isNum && lineNum > 0 && lineNum <= 1000000) {
            QString codeBody = line.mid(line.indexOf(" ") + 1);
            parseAndStoreLine(lineNum, codeBody);
        }
    }
    file.close();
    updateCodeDisplay();
    updateTreeDisplay();
    ui->textBrowser->append("Loaded: " + fileName);
}

void MainWindow::on_btnRunCode_clicked() { runProgram(); }
void MainWindow::on_btnClearCode_clicked() { clearProgram(); }
