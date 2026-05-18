#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QStackedWidget>
#include <QListWidget>
#include "homeoverviewwidget.h"

class FaceComparisonService;

class DashboardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardWidget(QWidget *parent = nullptr);
    HomeOverviewWidget *homeOverviewWidget() const { return m_homeOverviewWidget; }

signals:
    void logoutRequested();

private slots:
    void onNavigateToModule(int index);
    void onResetFaceClicked();

private:
    void setupUi();
    void setupSidebar();
    void setupContentArea();

    QListWidget *m_menuList;
    QStackedWidget *m_contentStack;
    HomeOverviewWidget *m_homeOverviewWidget;
    FaceComparisonService *m_faceComparisonService;
};

#endif // DASHBOARDWIDGET_H
