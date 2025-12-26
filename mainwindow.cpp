#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QDebug>


void EvaluationContext::setValue(QString var, int value) { vars[var] = value; }
int EvaluationContext::getValue(QString var) { return vars.value(var, 0); }
bool EvaluationContext::isDefined(QString var) { return vars.contains(var); }
void EvaluationContext::clear() { vars.clear(); }

ConstantExp::ConstantExp(int val) : value(val) {}
int ConstantExp::eval(EvaluationContext &) { return value; }
ExpressionType ConstantExp::type() { return CONSTANT; }
QString ConstantExp::toString() { return QString::number(value); }
void ConstantExp::printTree(QString &html, int level) {
    html += QString("&nbsp;").repeated(level * 4) + QString::number(value) + "<br>";
}

IdentifierExp::IdentifierExp(QString n) : name(n) {}
int IdentifierExp::eval(EvaluationContext &ctx) {
    if (!ctx.isDefined(name)) throw std::runtime_error("Variable not defined: " + name.toStdString());
    return ctx.getValue(name);
}
ExpressionType IdentifierExp::type() { return IDENTIFIER; }
QString IdentifierExp::toString() { return name; }
void IdentifierExp::printTree(QString &html, int level) {
    html += QString("&nbsp;").repeated(level * 4) + name + "<br>";
}

CompoundExp::CompoundExp(Expression *l, QString o, Expression *r) : op(o), lhs(l), rhs(r) {}
CompoundExp::~CompoundExp() { delete lhs; delete rhs; }
int CompoundExp::eval(EvaluationContext &ctx) {
    int l = lhs->eval(ctx);
    int r = rhs->eval(ctx);
    if (op == "+") return l + r;
    if (op == "-") return l - r;
    if (op == "*") return l * r;
    if (op == "/") {
        if (r == 0) throw std::runtime_error("Division by zero");
        return l / r;
    }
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


// REM
RemStmt::RemStmt(QString c) : comment(c) {}
void RemStmt::execute(EvaluationContext &, QString &) { /* Ignore */ }
void RemStmt::printTree(QString &html) {
    html += "&nbsp;&nbsp;&nbsp;&nbsp;REM<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;" + comment + "<br>";
}

//LET
LetStmt::LetStmt(QString v, Expression *e) : var(v), exp(e) {}
LetStmt::~LetStmt() { delete exp; }
void LetStmt::execute(EvaluationContext &ctx, QString &) {
    ctx.setValue(var, exp->eval(ctx));
}
void LetStmt::printTree(QString &html) {
    html += "&nbsp;&nbsp;&nbsp;&nbsp;LET =<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;" + var + "<br>";
    exp->printTree(html, 2);
}


PrintStmt::PrintStmt(Expression *e) : exp(e) {}
PrintStmt::~PrintStmt() { delete exp; }
void PrintStmt::execute(EvaluationContext &ctx, QString &output) {
    output = QString::number(exp->eval(ctx));
}
void PrintStmt::printTree(QString &html) {
    html += "&nbsp;&nbsp;&nbsp;&nbsp;PRINT<br>";
    exp->printTree(html, 2);
}


EndStmt::EndStmt() {}
void EndStmt::execute(EvaluationContext &, QString &) { /* Logic handled by runner */ }
void EndStmt::printTree(QString &html) {
    html += "&nbsp;&nbsp;&nbsp;&nbsp;END<br>";
}


// Tokenize
QStringList tokenize(QString line) {
    QStringList tokens;
    QString current;
    for (int i = 0; i < line.length(); ++i) {
        QChar c = line[i];
        if (c.isSpace()) {
            if (!current.isEmpty()) { tokens.append(current); current.clear(); }
        } else if (QString("+-*/()=").contains(c)) {
            if (!current.isEmpty()) { tokens.append(current); current.clear(); }
            tokens.append(QString(c));
        } else {
            current.append(c);
        }
    }
    if (!current.isEmpty()) tokens.append(current);
    return tokens;
}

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
    Expression *lhs = parseFactor(tokens);
    while (!tokens.isEmpty() && (tokens.first() == "*" || tokens.first() == "/")) {
        QString op = tokens.takeFirst();
        Expression *rhs = parseFactor(tokens);
        lhs = new CompoundExp(lhs, op, rhs);
    }
    return lhs;
}

Expression* MainWindow::parseFactor(QStringList &tokens) {
    if (tokens.isEmpty()) throw std::runtime_error("Unexpected end of expression");
    QString token = tokens.takeFirst();
    bool isNum;
    int val = token.toInt(&isNum);
    if (isNum) return new ConstantExp(val);
    if (token == "(") {
        Expression *exp = parseExpression(tokens);
        if (tokens.isEmpty() || tokens.takeFirst() != ")") throw std::runtime_error("Missing )");
        return exp;
    }
    return new IdentifierExp(token);
}

Statement* MainWindow::parseStatement(QString line) {
    QStringList tokens = tokenize(line);
    if (tokens.isEmpty()) return nullptr;
    QString cmd = tokens.takeFirst().toUpper();

    if (cmd == "REM") {
        return new RemStmt(line.mid(line.indexOf("REM") + 3).trimmed());
    } else if (cmd == "LET") {
        if (tokens.size() < 2 || tokens[1] != "=") throw std::runtime_error("Invalid LET syntax");
        QString var = tokens[0];
        tokens.takeFirst(); tokens.takeFirst(); // eat var and =
        return new LetStmt(var, parseExpression(tokens));
    } else if (cmd == "PRINT") {
        return new PrintStmt(parseExpression(tokens));
    } else if (cmd == "END") {
        return new EndStmt();
    }
    return nullptr;
}


MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);
    ui->textBrowser->append("Parser Loaded. Try typing: '10 LET A = 5 + 5'");
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::on_cmdLineEdit_editingFinished() {
    QString cmd = ui->cmdLineEdit->text().trimmed();
    if (cmd.isEmpty()) return;
    ui->cmdLineEdit->clear();
    

    try {
        bool isNum;
        int lineNum = cmd.split(" ")[0].toInt(&isNum);
        QString codeBody = isNum ? cmd.mid(cmd.indexOf(" ") + 1) : cmd;

        Statement* stmt = parseStatement(codeBody);
        if (stmt) {
            ui->CodeDisplay->append("Successfully Parsed: " + codeBody);
            // 简单测试 PrintTree
            QString html = "";
            stmt->printTree(html);
            ui->treeDisplay->setHtml(html);
            delete stmt;
        }
    } catch (std::exception &e) {
        ui->textBrowser->append("Syntax Error: " + QString(e.what()));
    }
}

void MainWindow::on_btnLoadCode_clicked() { QMessageBox::information(this, "Step 3", "Load not implemented yet."); }
void MainWindow::on_btnRunCode_clicked() { runProgram(); }
void MainWindow::on_btnClearCode_clicked() { clearProgram(); }

void MainWindow::clearProgram() {
    ui->CodeDisplay->clear();
    ui->treeDisplay->clear();
    context.clear();
}
void MainWindow::runProgram() {
    QMessageBox::information(this, "Step 3", "Program storage not implemented yet. (Wait for Step 4)");
}
void MainWindow::updateCodeDisplay() {}
void MainWindow::updateTreeDisplay() {}