#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>


void EvaluationContext::setValue(QString var, int value) {
    vars[var] = value;
}
int EvaluationContext::getValue(QString var) {
    if (!vars.contains(var)) return 0;
    return vars[var];
}
bool EvaluationContext::isDefined(QString var) {
    return vars.contains(var);
}
void EvaluationContext::clear() {
    vars.clear();
}


ConstantExp::ConstantExp(int val) : value(val) {}

int ConstantExp::eval(EvaluationContext &) {
    return value;
}
ExpressionType ConstantExp::type() { return CONSTANT; }
QString ConstantExp::toString() { return QString::number(value); }

void ConstantExp::printTree(QString &html, int level) {
    QString indent = QString("&nbsp;").repeated(level * 4); // 4个空格缩进
    html += indent + QString::number(value) + "<br>";
}


IdentifierExp::IdentifierExp(QString n) : name(n) {}

int IdentifierExp::eval(EvaluationContext &ctx) {
    if (!ctx.isDefined(name)) throw std::runtime_error("Variable not defined: " + name.toStdString());
    return ctx.getValue(name);
}
ExpressionType IdentifierExp::type() { return IDENTIFIER; }
QString IdentifierExp::toString() { return name; }

void IdentifierExp::printTree(QString &html, int level) {
    QString indent = QString("&nbsp;").repeated(level * 4);
    html += indent + name + "<br>";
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
    // 递归打印左右子树，缩进加深
    if (lhs) lhs->printTree(html, level + 1);
    if (rhs) rhs->printTree(html, level + 1);
}



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->textBrowser->append("System Initialized. Expressions module loaded.");
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_cmdLineEdit_editingFinished()
{
    QString cmd = ui->cmdLineEdit->text().trimmed();
    if (cmd.isEmpty()) return;
    ui->CodeDisplay->append(cmd);
    ui->cmdLineEdit->clear();
}

void MainWindow::on_btnLoadCode_clicked()
{
    QMessageBox::information(this, "Step 2", "Expression classes added. Next step: Basic Statements.");
}

void MainWindow::on_btnRunCode_clicked()
{
    runProgram();
}

void MainWindow::on_btnClearCode_clicked()
{
    clearProgram();
}

void MainWindow::clearProgram() {
    ui->CodeDisplay->clear();
    ui->textBrowser->clear();
    ui->treeDisplay->clear();
    context.clear(); 
}

void MainWindow::runProgram() {
    QMessageBox::information(this, "Step 2", "Parser not yet implemented.");
}

void MainWindow::updateCodeDisplay() {}
void MainWindow::updateTreeDisplay() {}