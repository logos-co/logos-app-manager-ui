#pragma once

#include <logos/installer/IconFetcher.h>
#include <logos/installer/Installer.h>
#include <logos/installer/LogosNames.h>

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <functional>

class QAbstractItemModel;

namespace logos::installer {
class CatalogClient;
class Consent;
class InstallModules;
class InstallProgress;
class OnlineWatch;
class PackageFilter;
class PackageModel;
class PackageModules;
}  // namespace logos::installer

namespace appmanager {

class AppSections;

// What the App Manager's page shows and does, on basecamp-installer-common:
// every repository's apps and the ones installed from a file, filtered as
// the page asks and listed by section; an app's details; and the installs,
// upgrades and uninstalls the person asks for, each of which Basecamp
// approves before anything happens. No module calls of its own: the backend
// hands it the modules it reads and installs through, and Basecamp's consent.
class AppManager : public QObject {
    Q_OBJECT

public:
    explicit AppManager(QObject* parent = nullptr);
    ~AppManager() override;

    // Once, before load().
    void setModules(logos::installer::PackageModules* packages,
                    logos::installer::InstallModules* installs,
                    logos::installer::Consent* consent);
    // package_manager's resolveFlatDependencies(name, true): a row for each
    // package `name` needs, with its `status` and whether only an optional
    // dependency asks for it (`optional`); `read` false when the call failed.
    // Each load reads it for every installed app before it ends: one missing
    // a package it needs is not installed, as for Basecamp, which won't open
    // it and hands it here.
    using ReadDependencies = std::function<void(
        const QString& name, std::function<void(const QVariantList& dependencies, bool read)> done)>;
    void setReadDependencies(ReadDependencies read) { m_readDependencies = std::move(read); }
    // For tests: how icons are fetched, how soon a burst of events reloads,
    // and how long a finished install's tile says Installed.
    void setIconFetch(logos::installer::IconFetcher::Fetch fetch);
    void setIconCacheDirectory(const QString& directory);
    void setDebounceInterval(int ms);
    void setClearDelay(int ms);

    // The first load, and Reload: every repository fetched again.
    void load();
    void refresh();

    // The modules' events, as the backend receives them.
    void onPackagesChanged();
    void onCatalogChanged();
    void onStorageStateChanged(const QString& state, const QString& error);
    void onSubscriptionArmed();
    void onDownloadProgress(const QString& name, quint64 received, quint64 total,
                            const QString& transport);

    // The list: AppSections over the filtered apps.
    QAbstractItemModel* apps() const;
    QVariantMap appRoleIds() const;

    void setSearchText(const QString& text);
    QString searchText() const;
    // "" or "All": every category.
    void setCategory(const QString& category);
    QString category() const;
    // logos::installer::PackageFilter::InstallState.
    void setInstallState(int state);
    int installState() const;
    void setShowUnavailable(bool show);
    bool showUnavailable() const;
    // "All", then each category among the apps.
    QStringList categories() const;
    // The apps listed; and whatever the filters, every app from an enabled
    // repository or a file, and those of them this host can install or has
    // installed.
    int visibleCount() const;
    int appCount() const { return m_appCount; }
    int availableCount() const { return m_availableCount; }

    bool loading() const;
    // The catalog has been read once; what the last read couldn't read, or "".
    bool loaded() const;
    QString loadError() const;
    bool online() const;
    QString downloadSource() const;
    QString storageState() const;
    QString hostVariant() const;
    int repositoryCount() const;
    // Those turned on, and the names of those of them whose own address
    // couldn't be read: the catalog has nothing of theirs.
    int enabledRepositoryCount() const { return m_enabledRepositoryCount; }
    QStringList unreachableRepositories() const { return m_unreachableRepositories; }

    // What the person asked for. Each asks Basecamp first; how it ended
    // comes as finished(). False when there is no such app or nothing to do.
    // install() does what the app's row offers: install it, upgrade,
    // downgrade or reinstall it to the version it shows, or bring in what
    // it is missing.
    // Only an app (ui_qml, not the shell) installs, uninstalls or opens its
    // details, and installs or opens only from a repository that is enabled.
    bool install(const QString& name, const QString& repositoryUrl);
    bool uninstall(const QString& name, const QString& repositoryUrl);

    // An intent this app provides, delivered through intents_module:
    // apps.install {name, repositoryUrl}, answered through `respond` once
    // taken on (an app just started waits for its catalog): its details, from
    // `repositoryUrl` when it has it as an app (the one it was picked from),
    // else the first repository that does, and for Basecamp's own request
    // (`requester` main_ui), the person's click there, install() too;
    // apps.search {query}, the page searching for it; apps.install_batch
    // {repositoryUrl, names}, only from Basecamp, answered when the batch is
    // over with {results} (below). False for an intent it doesn't provide.
    using Respond = std::function<void(bool ok, const QString& error, const QVariantMap& result)>;
    static bool provides(const QString& intent);
    bool deliver(const QString& intent, const QVariantMap& params, const QString& requester,
                 Respond respond);
    // How long a delivery waits for the catalog.
    void setDeliveryTimeout(int ms) { m_deliveryTimeoutMs = ms; }

    // A batch from Basecamp's link dialog (apps.install_batch, only Basecamp's
    // request): the apps of one repository the person checked
    // there, installed one after another so Basecamp is asked about one at a
    // time. Each still asks Basecamp, which answers those its dialog approved.
    // Per repository URL: {state: "installing"|"done"|"failed", total, done,
    // failed, current, percent}. A batch that installed everything goes after
    // the clear delay; one that didn't stays until the next for that
    // repository.
    QVariantMap batches() const;
    static constexpr int kMaxBatch = 20;
    // How much of an install's error a batch's answer carries.
    static constexpr int kMaxResultError = 2000;
    // For tests: how long a batch waits for its apps to be listed, and how
    // long a finished one stays.
    void setBatchWaitTimeout(int ms) { m_batchWaitMs = ms; }
    void setBatchClearDelay(int ms) { m_batchClearMs = ms; }

    void showDetails(const QString& name, const QString& repositoryUrl);
    void closeDetails();
    // Every role of the open app's row, by name, and `packages`: what it
    // brings (PackageModel::packagesBroughtBy()), an optional one's `selected`
    // included, each with `trust`: who signed it, as Basecamp's install dialog
    // judges it (trustOfBrought()), Logos's names included where Basecamp
    // holds them (readLogosNames()), once the keyring has answered. The app's
    // own is `trust` too, as what it is. Empty with none open.
    QVariantMap details() const { return m_details; }
    // The version of the open app (its row's), or of a package it brings, and
    // whether an optional package comes with it: they go to Basecamp with the
    // open app's install, which plans with them. Forgotten when the details
    // close. A version for anything the details don't show is no pick.
    void selectVersion(const QString& name, const QString& repositoryUrl, const QString& version);
    void setOptional(const QString& name, bool selected);

signals:
    void loadingChanged();
    void loadStateChanged();
    // Every read that failed, `error` as loadError() has it.
    void loadFailed(const QString& error);
    void onlineChanged();
    void downloadStateChanged();
    void hostVariantChanged();
    void repositoriesChanged();
    void categoriesChanged();
    void countsChanged();
    void filtersChanged();
    void detailsChanged();
    // `outcome`: logos::installer::Installer::Outcome as an int.
    void finished(const QString& name, int outcome, const QString& error);
    void changeEnded(const QString& change);
    // The page is asked to search for `query`, in its own field.
    void searchRequested(const QString& query);
    void batchesChanged();

private:
    struct Delivery {
        int id = 0;
        QString name;
        QString repositoryUrl;
        bool install = false;
        Respond respond;
    };

    int rowOf(const QString& name, const QString& repositoryUrl) const;

    struct Batch {
        QStringList names;
        int next = 0;
        int done = 0;
        int failed = 0;
        QString current;
        bool running = true;
        quint64 serial = 0;
        // Basecamp's request, answered when the batch is over with `results`:
        // [{name, outcome, error}] in the order they were tried.
        Respond respond;
        QVariantList results;
    };
    struct PendingBatch {
        quint64 serial = 0;
        QString repositoryUrl;
        QStringList names;
        Respond respond;
    };
    bool deliverBatch(const QVariantMap& params, const QString& requester, Respond respond);
    // Every name has a row of `repositoryUrl` in the list now.
    bool batchListed(const QString& repositoryUrl, const QStringList& names) const;
    void beginBatch(const QString& repositoryUrl, const QStringList& names, Respond respond);
    void runBatch(const QString& repositoryUrl);
    void takePendingBatches(bool deadline, quint64 serial = 0);
    QHash<QString, Batch> m_batches;
    QList<PendingBatch> m_pendingBatches;
    quint64 m_batchSerial = 0;
    int m_batchWaitMs = 30 * 1000;
    int m_batchClearMs = 10 * 1000;
    // `name`'s details, from `repositoryUrl` when it has it as an app, else
    // the first repository that does, and with `install`, install() too.
    bool openByName(const QString& name, bool install, const QString& repositoryUrl = {});
    // An app: ui_qml, and not the shell.
    static bool isApp(const QVariantMap& row);
    static bool isApp(const QString& type, const QString& name);
    // From a repository that is enabled, or from a file.
    bool fromEnabledSource(const QVariantMap& row) const;
    bool fromEnabledSource(const QString& repositoryUrl) const;
    void takeDeliveries();
    void applyRepositories();
    // What the installed apps miss (setReadDependencies()), into the model;
    // then the load is over.
    void readMissingDependencies();
    void applyMissingDependencies(const QStringList& apps, const QHash<QString, QStringList>& missing);
    void recount();
    void refreshDetails();
    // A package the open details show besides the app, from `repositoryUrl`.
    bool showsPackage(const QString& name, const QString& repositoryUrl) const;
    // Who the person trusts (PackageModules::listTrustedKeys()), read again
    // for each details shown and after what is installed changes: trusting a
    // publisher comes with an install.
    void readTrustedKeys();
    // Logos's names (LogosNames.h) as package_downloader held them at the
    // last catalogue load (CatalogClient::logosNames()), with Logos's own
    // index (defaultRepositoryUrl()), where the Basecamp that started App
    // Manager holds them; none where it doesn't, as a build its developer
    // made doesn't.
    void readLogosNames();
    // The open details' picks, for its install ({versions, optional}), and
    // putting them back as they were.
    QVariantMap choicesFor(const QString& name, const QString& repositoryUrl) const;
    void forgetPicks();
    // Its open details change something: an optional package ticked, or a
    // version picked for one it needs.
    bool changesPending(const QString& name, const QString& repositoryUrl) const;

    logos::installer::PackageModel* m_model;
    logos::installer::InstallProgress* m_progress;
    logos::installer::PackageFilter* m_filter;
    AppSections* m_sections;
    logos::installer::OnlineWatch* m_online;
    logos::installer::IconFetcher* m_icons;
    logos::installer::CatalogClient* m_catalog = nullptr;
    logos::installer::Installer* m_installer = nullptr;
    logos::installer::PackageModules* m_packages = nullptr;
    QVariantList m_trustedKeys;
    bool m_keysRead = false;      // the last answer read it
    bool m_keysAnswered = false;  // any answer came
    int m_keyReads = 0;           // the newest asked; only its answer counts
    logos::trust::OfficialNames m_logosNames;
    int m_debounceMs = -1;
    int m_clearDelayMs = -1;

    ReadDependencies m_readDependencies;
    int m_dependencyReads = 0;    // the newest asked; only its answers count
    bool m_readingDependencies = false;
    QSet<QString> m_missingDependencies;  // the apps the model has missing some
    int m_appCount = 0;
    int m_availableCount = 0;

    QSet<QString> m_disabledRepositories;
    int m_enabledRepositoryCount = 0;
    QStringList m_unreachableRepositories;
    QString m_category;
    QStringList m_categories{QStringLiteral("All")};
    QList<Delivery> m_deliveries;
    int m_nextDelivery = 0;
    int m_deliveryTimeoutMs = 8000;

    QString m_detailsName;
    QString m_detailsRepositoryUrl;
    QVariantMap m_details;
    // The open details' picks: optional packages ticked (name -> bool), and
    // the versions of the packages it brings (name -> version).
    QVariantMap m_optional;
    QVariantMap m_versions;
};

}  // namespace appmanager
