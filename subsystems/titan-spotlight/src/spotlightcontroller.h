#pragma once

#include <QObject>
#include <QFutureWatcher>
#include <QTimer>
#include <memory>
#include <QVariantList>
#include <QVariantMap>
#include <QHash>
#include <QSet>
#include <QStringList>

#include "appindexer.h"
#include "calculator.h"
#include "clipboard.h"
#include "fileindexer.h"

struct UsageStats {
    int count = 0;
    qint64 lastUsedEpoch = 0;
};

class SpotlightController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(int selectedIndex READ selectedIndex WRITE setSelectedIndex NOTIFY selectedIndexChanged)
    Q_PROPERTY(bool searchingFiles READ searchingFiles NOTIFY resultsChanged)
    Q_PROPERTY(bool expanded READ expanded NOTIFY expandedChanged)
    Q_PROPERTY(bool hasCalcResult READ hasCalcResult NOTIFY calcResultChanged)
    Q_PROPERTY(QString calcFormula READ calcFormula NOTIFY calcResultChanged)
    Q_PROPERTY(QString calcResult READ calcResult NOTIFY calcResultChanged)
    Q_PROPERTY(QString calcKind READ calcKind NOTIFY calcResultChanged)
    Q_PROPERTY(QStringList calcBreakdown READ calcBreakdown NOTIFY calcResultChanged)
    Q_PROPERTY(bool isClipboardMode READ isClipboardMode WRITE setClipboardMode NOTIFY clipboardModeChanged)
    Q_PROPERTY(bool isFileMode READ isFileMode NOTIFY queryChanged)
    Q_PROPERTY(bool isCommandMode READ isCommandMode NOTIFY queryChanged)
    Q_PROPERTY(QString viewMode READ viewMode WRITE setViewMode NOTIFY viewModeChanged)
    Q_PROPERTY(QString activeCategory READ activeCategory WRITE setActiveCategory NOTIFY activeCategoryChanged)
    Q_PROPERTY(int gridColumns READ gridColumns NOTIFY viewModeChanged)

public:
    explicit SpotlightController(QObject *parent = nullptr);

    QString query() const { return m_query; }
    void setQuery(const QString &q);

    QVariantList results() const { return m_results; }
    int selectedIndex() const { return m_selectedIndex; }
    void setSelectedIndex(int idx);

    bool expanded() const;
    bool searchingFiles() const { return !m_fileQuery.isEmpty(); }

    bool hasCalcResult() const { return m_calcResult.valid; }
    QString calcFormula() const { return m_calcResult.formula; }
    QString calcResult() const { return m_calcResult.formattedResult; }
    QString calcKind() const { return m_calcResult.kind; }
    QStringList calcBreakdown() const { return m_calcResult.breakdown; }

    bool isClipboardMode() const { return m_isClipboardMode; }
    void setClipboardMode(bool enabled);
    bool isFileMode() const;
    bool isCommandMode() const;

    QString viewMode() const { return m_viewMode; }
    void setViewMode(const QString &mode);

    QString activeCategory() const { return m_activeCategory; }
    void setActiveCategory(const QString &category);

    int gridColumns() const;

    Q_INVOKABLE void selectNext();
    Q_INVOKABLE void selectPrev();
    Q_INVOKABLE void selectUp();
    Q_INVOKABLE void selectDown();
    Q_INVOKABLE void selectPageUp();
    Q_INVOKABLE void selectPageDown();
    Q_INVOKABLE void selectLeft();
    Q_INVOKABLE void selectRight();
    Q_INVOKABLE void openBrowseMode();
    Q_INVOKABLE void toggleClipboardMode();
    Q_INVOKABLE void cycleViewMode();
    Q_INVOKABLE void cycleCategory(int delta = 1);
    Q_INVOKABLE void activateCurrent();
    Q_INVOKABLE void secondaryActivateCurrent();
    Q_INVOKABLE void activate(int index);
    Q_INVOKABLE void togglePinCurrent();
    Q_INVOKABLE void togglePin(int index);
    Q_INVOKABLE void copyCalcResult();
    Q_INVOKABLE void copyCurrentDetail();
    Q_INVOKABLE QString clipboardFullText(const QString &rawLine);
    Q_INVOKABLE QString filePreviewText(const QString &filePath);
    Q_INVOKABLE int folderItemCount(const QString &dirPath);
    Q_INVOKABLE void reset();
    Q_INVOKABLE void refreshApps();

signals:
    void queryChanged();
    void resultsChanged();
    void selectedIndexChanged();
    void expandedChanged();
    void calcResultChanged();
    void clipboardModeChanged();
    void viewModeChanged();
    void activeCategoryChanged();
    void closeRequested();

private:
    void updateResults();
    void executeAction(const QVariantMap &item, bool secondary = false);
    void recordAppUsage(const QString &appId);
    int frecencyBonus(const QString &appId) const;
    void loadPreferences();
    void savePreferences() const;
    static QString classifyAppGroup(const AppEntry &entry);
    static QString formatGroupLabel(const QString &group);
    static QVariantMap makeAppItem(const AppEntry &entry, const QString &section,
                                   bool isPinned, int useCount, const QString &group);
    static QVariantMap makeFileItem(const FileEntry &entry, const QString &section);

    QString m_query;
    QVariantList m_results;
    int m_selectedIndex = 0;
    CalcResult m_calcResult;
    bool m_isClipboardMode = false;
    bool m_browseWhenEmpty = false;
    bool m_lastExpanded = false;
    QString m_viewMode = QStringLiteral("list");
    QString m_activeCategory = QStringLiteral("ALL");

    AppIndexer m_indexer;
    // Only one worker owns the index at a time. Its lifetime can exceed the window's.
    std::shared_ptr<FileIndexer> m_fileIndexer = std::make_shared<FileIndexer>();
    QFutureWatcher<QList<FileSearchResult>> m_fileWorker;
    QTimer m_fileDebounce;
    QString m_fileQuery;
    quint64 m_generation = 0;
    quint64 m_runningGeneration = 0;
    bool m_fileBusy = false;
    void startFileSearch();
    void finishFileSearch();
    QFutureWatcher<QList<ClipboardEntry>> m_clipWorker;
    QList<ClipboardEntry> m_clipEntries;
    bool m_clipLoaded = false;
    bool m_clipLoading = false;
    void startClipboardRefresh();
    void finishClipboardRefresh();
    QList<QVariantMap> m_systemActions;

    QStringList m_pinnedIds;
    QSet<QString> m_pinnedSet;
    QHash<QString, UsageStats> m_usage;
    QHash<QString, QString> m_clipDecodeCache;
    QHash<QString, QString> m_filePreviewCache;
};
