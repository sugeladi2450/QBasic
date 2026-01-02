#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QString>
#include <QStringList>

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
    virtual int eval(EvaluationContext &ctx) = 0;
    virtual ExpressionType type() = 0;
    virtual QString toString() = 0;
    virtual void printTree(QString &html, int level) = 0;
};

class ConstantExp : public Expression {
public:
    ConstantExp(int val);
    int eval(EvaluationContext &) override;
    ExpressionType type() override;
    QString toString() override;
    void printTree(QString &html, int level) override;
private:
    int value;
};

class IdentifierExp : public Expression {
public:
    IdentifierExp(QString n);
    int eval(EvaluationContext &ctx) override;
    ExpressionType type() override;
    QString toString() override;
    void printTree(QString &html, int level) override;
private:
    QString name;
};

class CompoundExp : public Expression {
public:
    CompoundExp(Expression *l, QString o, Expression *r);
    ~CompoundExp();
    int eval(EvaluationContext &ctx) override;
    ExpressionType type() override;
    QString toString() override;
    void printTree(QString &html, int level) override;
private:
    QString op;
    Expression *lhs;
    Expression *rhs;
};

class Statement {
public:
    virtual ~Statement() {}
    virtual void execute(EvaluationContext &ctx, int &nextLine, QString &output) = 0;
    virtual void printTree(QString &html, QString prefix, EvaluationContext &ctx) = 0;
    virtual void resetCount() { executionCount = 0; }
protected:
    int executionCount = 0;
};

class RemStmt : public Statement {
public:
    RemStmt(QString c);
    void execute(EvaluationContext &, int &, QString &) override;
    void printTree(QString &html, QString prefix, EvaluationContext &) override;
private:
    QString comment;
};

class LetStmt : public Statement {
public:
    LetStmt(QString v, Expression *e);
    ~LetStmt();
    void execute(EvaluationContext &ctx, int &, QString &) override;
    void printTree(QString &html, QString prefix, EvaluationContext &ctx) override;
private:
    QString var;
    Expression *exp;
};

class PrintStmt : public Statement {
public:
    PrintStmt(Expression *e);
    ~PrintStmt();
    void execute(EvaluationContext &ctx, int &, QString &output) override;
    void printTree(QString &html, QString prefix, EvaluationContext &) override;
private:
    Expression *exp;
};

class EndStmt : public Statement {
public:
    EndStmt();
    void execute(EvaluationContext &, int &nextLine, QString &) override;
    void printTree(QString &html, QString prefix, EvaluationContext &) override;
};

class GotoStmt : public Statement {
public:
    GotoStmt(int target);
    void execute(EvaluationContext &, int &nextLine, QString &) override;
    void printTree(QString &html, QString prefix, EvaluationContext &) override;
private:
    int targetLine;
};

class IfStmt : public Statement {
public:
    IfStmt(Expression *l, QString o, Expression *r, int t);
    ~IfStmt();
    void execute(EvaluationContext &ctx, int &nextLine, QString &) override;
    void printTree(QString &html, QString prefix, EvaluationContext &) override;
    void resetCount() override;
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
    InputStmt(QString v);
    void execute(EvaluationContext &ctx, int &, QString &) override;
    void printTree(QString &html, QString prefix, EvaluationContext &) override;
private:
    QString var;
};

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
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
    QMap<int, QString> programCode;
    QMap<int, Statement*> programStmts;
    EvaluationContext context;

    void clearProgram();
    void parseAndStoreLine(int lineNum, QString codeBody);
    void updateCodeDisplay();
    void updateTreeDisplay();
    void runProgram();
    bool isValidIdentifier(QString name);

    Expression* parseExpression(QStringList &tokens);
    Expression* parseTerm(QStringList &tokens);
    Expression* parseExponent(QStringList &tokens);
    Expression* parseFactor(QStringList &tokens);
    Statement* parseStatement(QString line);
};

#endif
