#pragma once

#include <gtkmm/button.h>
#include <gtkmm/enums.h>
#include <gtkmm/label.h>
#include <json/value.h>

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "AModule.hpp"
#include "bar.hpp"
#include "modules/hyprland/backend.hpp"
#include "modules/hyprland/windowcreationpayload.hpp"
#include "modules/hyprland/fancy-workspace.hpp"
#include "util/enum.hpp"
#include "util/icon_loader.hpp"
#include "util/popup_ipc_client.hpp"
#include "util/regex_collection.hpp"
#include "util/thumbnail_cache.hpp"

using WindowAddress = std::string;

namespace waybar::modules::hyprland {

class FancyWorkspace;
class FancyWorkspaces;

class FancyWorkspaces : public AModule, public EventHandler {
 public:
  FancyWorkspaces(const std::string&, const waybar::Bar&, const Json::Value&);
  ~FancyWorkspaces() override;
  void update() override;
  void init();

  auto allOutputs() const -> bool { return m_allOutputs; }
  auto showSpecial() const -> bool { return m_showSpecial; }
  auto activeOnly() const -> bool { return m_activeOnly; }
  auto specialVisibleOnly() const -> bool { return m_specialVisibleOnly; }
  auto persistentOnly() const -> bool { return m_persistentOnly; }
  auto moveToMonitor() const -> bool { return m_moveToMonitor; }
  auto enableTaskbar() const -> bool { return m_enableTaskbar; }
  auto taskbarWithIcon() const -> bool { return m_taskbarWithIcon; }
  auto showThumbnails() const -> bool { return m_showThumbnails; }

  auto getBarOutput() const -> std::string { return m_bar.output->name; }
  auto formatBefore() const -> std::string { return m_formatBefore; }
  auto formatAfter() const -> std::string { return m_formatAfter; }
  auto taskbarFormatBefore() const -> std::string { return m_taskbarFormatBefore; }
  auto taskbarFormatAfter() const -> std::string { return m_taskbarFormatAfter; }
  auto taskbarIconSize() const -> int { return m_taskbarIconSize; }
  auto taskbarOrientation() const -> Gtk::Orientation { return m_taskbarOrientation; }
  auto taskbarReverseDirection() const -> bool { return m_taskbarReverseDirection; }
  auto onClickWindow() const -> std::string { return m_onClickWindow; }
  auto getIgnoredWindows() const -> std::vector<std::regex> { return m_ignoreWindows; }

  util::PopupIPCClient& popupClient() { return m_popupClient; }
  util::ThumbnailCache& thumbnailCache() { return m_thumbnailCache; }

  enum class ActiveWindowPosition { NONE, FIRST, LAST };
  auto activeWindowPosition() const -> ActiveWindowPosition { return m_activeWindowPosition; }

  enum class ShowWindowIcons { NONE, CURRENT_GROUP, ALL };
  auto showWindowIcons() const -> ShowWindowIcons { return m_showWindowIcons; }
  auto windowIconSize() const -> int { return m_windowIconSize; }

  std::string getRewrite(std::string window_class, std::string window_title);
  std::string& getWindowSeparator() { return m_formatWindowSeparator; }
  bool isWorkspaceIgnored(std::string const& workspace_name);

  bool windowRewriteConfigUsesTitle() const { return m_anyWindowRewriteRuleUsesTitle; }
  const IconLoader& iconLoader() const { return m_iconLoader; }
  IPC& getIpc() { return m_ipc; }
  
  // Helper methods for icon handling
  struct WindowInfo {
    std::string windowClass;
    std::string windowTitle;
    std::string windowAddress;
  };
  
  std::vector<std::string> getWorkspaceWindowClasses(FancyWorkspace* ws);
  std::vector<WindowInfo> getWorkspaceWindows(FancyWorkspace* ws);
  std::optional<std::string> getIconNameForClass(const std::string& windowClass);
  bool isWorkspaceInActiveGroup(const std::string& workspaceName);

  // Hyprland 0.57 (hyprwm/Hyprland#16140) dropped the numeric "id" of named and
  // special workspaces in favour of a string "address" (the name for named ones,
  // stable across renames). This module keys workspaces by int, so a named
  // workspace's address is mapped to a stable synthetic negative id. Numbered
  // workspaces keep their number; legacy payloads that still carry "id" are
  // read as before, so older Hyprland keeps working.
  int workspaceIdFromJson(Json::Value const& workspace);
  std::optional<int> workspaceIdForAddress(std::string const& address, bool allocate = true);

 private:
  void onEvent(const std::string& e) override;
  void updateWindowCount();
  void sortSpecialCentered();
  void sortWorkspaces();
  void createWorkspace(Json::Value const& workspace_data,
                       Json::Value const& clients_data = Json::Value::nullRef);
  
  // Project collapsing
  std::optional<std::string> extractProjectPrefix(const std::string& workspaceName);
  std::string extractNumber(const std::string& workspaceName);
  int countWorkspacesInProject(const std::string& prefix);
  std::unique_ptr<Gtk::Button> createLabelButton(const std::string& text);
  void applyProjectCollapsing();

  static Json::Value createMonitorWorkspaceData(std::string const& name,
                                                std::string const& monitor);
  void removeWorkspace(std::string const& workspaceString);
  void setUrgentWorkspace(std::string const& windowaddress);
  void clearWindowUrgency(std::string const& windowAddress);

  // Config
  void parseConfig(const Json::Value& config);
  auto populateIconsMap(const Json::Value& formatIcons) -> void;
  static auto populateBoolConfig(const Json::Value& config, const std::string& key, bool& member)
      -> void;
  auto populateSortByConfig(const Json::Value& config) -> void;
  auto populateIgnoreWorkspacesConfig(const Json::Value& config) -> void;
  auto populateFormatWindowSeparatorConfig(const Json::Value& config) -> void;
  auto populateWindowRewriteConfig(const Json::Value& config) -> void;
  auto populateWorkspaceTaskbarConfig(const Json::Value& config) -> void;

  void registerIpc();

  // workspace events
  void onWorkspaceActivated(std::string const& payload);
  void onSpecialWorkspaceActivated(std::string const& payload);
  void onWorkspaceDestroyed(std::string const& payload);
  void onWorkspaceCreated(std::string const& payload,
                          Json::Value const& clientsData = Json::Value::nullRef);
  void onWorkspaceMoved(std::string const& payload);
  void onWorkspaceRenamed(std::string const& payload);
  static std::optional<int> parseWorkspaceId(std::string const& workspaceIdStr);

  // monitor events
  void onMonitorFocused(std::string const& payload);

  // window events
  void onWindowOpened(std::string const& payload);
  void onWindowClosed(std::string const& addr);
  void onWindowMoved(std::string const& payload);

  void onWindowTitleEvent(std::string const& payload);
  void onActiveWindowChanged(WindowAddress const& payload);

  void onConfigReloaded();

  int windowRewritePriorityFunction(std::string const& window_rule);

  // event payload management
  template <typename... Args>
  static std::string makePayload(Args const&... args);
  static std::pair<std::string, std::string> splitDoublePayload(std::string const& payload);
  static std::tuple<std::string, std::string, std::string> splitTriplePayload(
      std::string const& payload);

  // Update methods
  void doUpdate();
  void removeWorkspacesToRemove();
  void createWorkspacesToCreate();
  std::vector<int> getVisibleWorkspaces();
  void updateWorkspaceStates();
  bool updateWindowsToCreate();

  void extendOrphans(int workspaceId, Json::Value const& clientsJson);
  void registerOrphanWindow(FancyWindowCreationPayload create_window_payload);

  void initializeWorkspaces();
  void setCurrentMonitorId();
  void loadPersistentWorkspacesFromConfig(Json::Value const& clientsJson);
  void loadPersistentWorkspacesFromWorkspaceRules(const Json::Value& clientsJson);

  void executeHook(const std::string& command, const std::string& workspaceName,
                   const std::string& workspaceMonitor, int workspaceId);

  bool m_allOutputs = false;
  bool m_showSpecial = false;
  bool m_activeOnly = false;
  bool m_specialVisibleOnly = false;
  bool m_persistentOnly = false;
  bool m_moveToMonitor = false;
  bool m_collapseInactiveProjects = false;
  bool m_transformWorkspaceNames = false;
  bool m_showThumbnails = false;
  Json::Value m_persistentWorkspaceConfig;

  // Map for windows stored in workspaces not present in the current bar.
  // This happens when the user has multiple monitors (hence, multiple bars)
  // and doesn't share windows across bars (a.k.a `all-outputs` = false)
  std::map<WindowAddress, FancyWindowRepr, std::less<>> m_orphanWindowMap;

  enum class SortMethod { ID, NAME, NUMBER, SPECIAL_CENTERED, DEFAULT };
  util::EnumParser<SortMethod> m_enumParser;
  SortMethod m_sortBy = SortMethod::DEFAULT;
  std::map<std::string, SortMethod> m_sortMap = {{"ID", SortMethod::ID},
                                                 {"NAME", SortMethod::NAME},
                                                 {"NUMBER", SortMethod::NUMBER},
                                                 {"SPECIAL-CENTERED", SortMethod::SPECIAL_CENTERED},
                                                 {"DEFAULT", SortMethod::DEFAULT}};

  std::string m_formatBefore;
  std::string m_formatAfter;

  std::map<std::string, std::string> m_iconsMap;
  util::RegexCollection m_windowRewriteRules;
  bool m_anyWindowRewriteRuleUsesTitle = false;
  std::string m_formatWindowSeparator;

  bool m_withIcon;
  uint64_t m_monitorId;
  int m_activeWorkspaceId;
  std::map<std::string, int> m_syntheticWorkspaceIds;
  int m_nextSyntheticWorkspaceId = -1000;  // clear of -99 (generic special)
  std::string m_activeSpecialWorkspaceName;
  std::vector<std::unique_ptr<FancyWorkspace>> m_workspaces;
  std::vector<std::pair<Json::Value, Json::Value>> m_workspacesToCreate;
  std::vector<std::string> m_workspacesToRemove;
  std::vector<FancyWindowCreationPayload> m_windowsToCreate;

  IconLoader m_iconLoader;
  bool m_enableTaskbar = false;
  bool m_updateActiveWindow = false;
  bool m_taskbarWithIcon = false;
  bool m_taskbarWithTitle = false;
  std::string m_taskbarFormatBefore;
  std::string m_taskbarFormatAfter;
  int m_taskbarIconSize = 16;
  Gtk::Orientation m_taskbarOrientation = Gtk::ORIENTATION_HORIZONTAL;
  bool m_taskbarReverseDirection = false;
  util::EnumParser<ActiveWindowPosition> m_activeWindowEnumParser;
  ActiveWindowPosition m_activeWindowPosition = ActiveWindowPosition::NONE;
  std::map<std::string, ActiveWindowPosition> m_activeWindowPositionMap = {
      {"NONE", ActiveWindowPosition::NONE},
      {"FIRST", ActiveWindowPosition::FIRST},
      {"LAST", ActiveWindowPosition::LAST},
  };
  std::string m_onClickWindow;
  std::string m_currentActiveWindowAddress;

  ShowWindowIcons m_showWindowIcons = ShowWindowIcons::ALL;
  int m_windowIconSize = 16;

  std::vector<std::regex> m_ignoreWorkspaces;
  std::vector<std::regex> m_ignoreWindows;
  
  std::string m_onWorkspaceCreated;
  std::string m_onWorkspaceDestroyed;
  
  // Project collapsing state
  std::vector<Gtk::Box*> m_collapsedGroups;  // Container boxes for collapsed groups
  std::vector<Gtk::Box*> m_expandedGroupBoxes;  // Container boxes for expanded group brackets
  std::vector<std::unique_ptr<Gtk::Button>> m_labelButtons;
  
  // Track last active workspace per group+monitor for collapsed button clicks
  std::map<std::string, std::string> m_lastActivePerGroup;
  
  // Track urgent window addresses for precise urgent styling
  std::set<std::string> m_urgentWindows;
  
  // Helper method for smart window selection in collapsed icons
  std::string selectBestWindowForIcon(
    const std::vector<std::string>& addresses,
    const std::map<std::string, std::string>& addressToWorkspace,
    const std::string& groupPrefix,
    const std::string& monitor
  );

  std::mutex m_mutex;
  const Bar& m_bar;
  Gtk::Box m_box;
  IPC& m_ipc;
  
  util::ThumbnailCache m_thumbnailCache;
  void captureThumbnailsForWorkspace(const std::string& workspaceName);
  
  // Popup daemon IPC client for interactive thumbnails
  util::PopupIPCClient m_popupClient;
};

}  // namespace waybar::modules::hyprland
