#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QString>
#include <stdexcept>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE


class EvaluationContext {
public:
    void setValue(QString var, int value);
    int getValue(QString var);
    bool isDefined(QString var);
    void clear();
private:
    QMap<QString, int> vars;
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
    QString getOp() { return op; }
    Expression* getLHS() { return lhs; }
    Expression* getRHS() { return rhs; }
private:
    QString op;
    Expression *lhs, *rhs;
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

    void clearProgram();
    void runProgram();
    void updateCodeDisplay();
    void updateTreeDisplay();
};

#endif // MAINWINDOW_H