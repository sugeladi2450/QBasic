#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QString>
#include <QStringList>
#include <stdexcept>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class EvaluationContext {
public:
    void setValue(QString var, int value);
    int getValue(QString var);
    bool isDefined(QString var);

    void incrementUsage(QString var);
    int getUsage(QString var);

    void clear();

private:
    QMap<QString, int> vars;
    QMap<QString, int> varUsageCounts;
};

enum ExpressionType { CONSTANT, IDENTIFIER, COMPOUND };

class Expression {
public:
    virtual ~Expression() {}
    virtual int eval(EvaluationContext &context) = 0;
    virtual ExpressionType type() = 0;
    virtual QString toString() = 0;
    virtual void printTree(QString &html, int level) = 0;
};

class ConstantExp : public Expression {
public:
    ConstantExp(int val);
    int eval(EvaluationContext &context) override;
    ExpressionType type() override;
    QString toString() override;
    void printTree(QString &html, int level) override;
private:
    int value;
};

class IdentifierExp : public Expression {
public:
    IdentifierExp(QString name);
    int eval(EvaluationContext &context) override;
    ExpressionType type() override;
    QString toString() override;
    void printTree(QString &html, int level) override;
private:
    QString name;
};

class CompoundExp : public Expression {
public:
    CompoundExp(Expression *lhs, QString op, Expression *rhs);
    virtual ~CompoundExp();
    int eval(EvaluationContext &context) override;
    ExpressionType type() override;
    QString toString() override;
    void printTree(QString &html, int level) override;
private:
    QString op;
    Expression *lhs, *rhs;
};

class Statement {
public:
    Statement() : executionCount(0) {}
    virtual ~Statement() {}

    virtual void resetCount() { executionCount = 0; }

    virtual void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) = 0;

    virtual void printTree(QString &html, QString prefix, EvaluationContext &context) = 0;

protected:
    int executionCount;
};

class RemStmt : public Statement {
public:
    RemStmt(QString comment);
    void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) override;
    void printTree(QString &html, QString prefix, EvaluationContext &context) override;
private:
    QString comment;
};

class LetStmt : public Statement {
public:
    LetStmt(QString var, Expression *exp);
    ~LetStmt();
    void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) override;
    void printTree(QString &html, QString prefix, EvaluationContext &context) override;
private:
    QString var;
    Expression *exp;
};

class PrintStmt : public Statement {
public:
    PrintStmt(Expression *exp);
    ~PrintStmt();
    void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) override;
    void printTree(QString &html, QString prefix, EvaluationContext &context) override;
private:
    Expression *exp;
};

class EndStmt : public Statement {
public:
    EndStmt();
    void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) override;
    void printTree(QString &html, QString prefix, EvaluationContext &context) override;
};

class GotoStmt : public Statement {
public:
    GotoStmt(int target);
    void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) override;
    void printTree(QString &html, QString prefix, EvaluationContext &context) override;
private:
    int targetLine;
};

class IfStmt : public Statement {
public:
    IfStmt(Expression *lhs, QString op, Expression *rhs, int target);
    ~IfStmt();

    void resetCount() override;

    void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) override;
    void printTree(QString &html, QString prefix, EvaluationContext &context) override;
private:
    Expression *lhs;
    Expression *rhs;
    QString op;
    int targetLine;

    int trueCount;
    int falseCount;
};

class InputStmt : public Statement {
public:
    InputStmt(QString var);
    void execute(EvaluationContext &context, int &nextLine, QString &outputBuffer) override;
    void printTree(QString &html, QString prefix, EvaluationContext &context) override;
private:
    QString var;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_cmdLineEdit_editingFinished();
    void on_btnLoadCode_clicked();
    void on_btnRunCode_clicked();
    void on_btnClearCode_clicked();

private:
    Ui::MainWindow *ui;
    EvaluationContext context;
    QMap<int, QString> programCode;
    QMap<int, Statement*> programStmts;

    void clearProgram();
    void runProgram();
    void updateCodeDisplay();
    void updateTreeDisplay();
    void parseAndStoreLine(int lineNum, QString codeBody);

    bool isValidIdentifier(QString name);

    Statement* parseStatement(QString line);
    Expression* parseExpression(QStringList &tokens);
    Expression* parseTerm(QStringList &tokens);
    Expression* parseFactor(QStringList &tokens);
};

#endif // MAINWINDOW_H
