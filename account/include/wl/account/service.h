#pragma once

#include "wl/account/cloud.h"
#include "wl/account/location.h"

#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

namespace wl::account {

struct AccountView {
    bool configured = false;
    bool busy = false;
    bool signed_in = false;
    bool warning = false;
    bool save_locked = false;
    bool confirm_email = false;  // el último registro o inicio de sesión espera la confirmación del correo
    bool identity_ready = false;
    std::string local_owner;
    std::string alias;
    std::string message;
    fs::path history_location;
    std::vector<RevisionSummary> save_history;
};

class AccountService {
public:
    AccountService(Config config, const fs::path& data_root, std::function<void()> wake);
    ~AccountService();
    AccountView view() const;
    // Copia de la sesión activa para otros servicios (p. ej. la nube de Pokémon). Sin token si no hay sesión.
    Session session() const;
    const Config& config() const { return config_; }
    const fs::path& data_root() const { return data_root_; }

    void sign_in(std::string email, std::string password, bool register_account);
    void sign_out();
    void request_recovery(std::string email);
    void resend_confirmation(std::string email);
    void reset_password(std::string email, std::string code, std::string password);
    void set_alias(std::string alias);
    void sync_mod_catalog(std::string game_id, fs::path install_root, bool upload);
    std::optional<SaveLocation> local_save(const std::string& game, const fs::path& install_root,
                                           const InstallStatus& status) const;
    void enable_save(SaveLocation location);
    bool synchronize_save(SaveLocation location);
    bool resume_save_queue(SaveLocation location);
    void list_cloud_saves(SaveLocation location);
    void export_local_save(SaveLocation location);
    void restore_cloud_save(SaveLocation location, std::string revision_id = {});

private:
    using Clock = std::chrono::steady_clock;
    bool post(std::function<void()> job, bool lock_save = false);
    void run();
    void resume();
    void renew();
    void accept(AuthResult result);
    void feedback(std::string message, bool warning);
    void account(bool signed_in, std::string alias = {});
    void upload_save_queue(const SaveLocation& location);
    void retry_save_uploads();
    void defer_save_upload(const SaveLocation& location);

    void publish_session();

    const Config config_;
    std::unique_ptr<upd::HttpClient> http_;
    AuthClient client_;
    CloudClient cloud_;
    const fs::path data_root_;
    SessionVault vault_;
    const std::function<void()> wake_;
    mutable std::mutex mutex_;
    std::condition_variable changed_;
    AccountView view_;
    Session shared_session_;
    std::function<void()> job_;
    bool stop_ = false;

    // Solo se accede desde el hilo de cuentas.
    Session session_;
    Clock::time_point next_refresh_ = Clock::time_point::max();
    Clock::time_point next_save_retry_ = Clock::time_point::max();
    std::map<fs::path, SaveLocation> save_retries_;
    std::chrono::seconds backoff_{5};
    std::thread worker_;
};

}  // namespace wl::account
