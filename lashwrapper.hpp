#ifndef LASHWRAPPER_HPP
#define LASHWRAPPER_HPP

#include <string>

#include <sigc++/sigc++.h>

#include "lashserverinterface.hpp"
#include "lashprogramlist.hpp"


using namespace sigc;
using namespace std;


class LASHWrapper : public trackable {
public:
  
  LASHWrapper(int* argv, char*** argv);

  void start_lashd();
  void stop_lashd();
  
  void restore_session(const string& dir);
  void save_session();
  void close_session();
  
  const vector<LASHProgram>& get_programs() const;

  void run_loop();
  
  sigc::signal<void> signal_lashd_started;
  sigc::signal<void> signal_lashd_stopped;
  sigc::signal<void, const string&> signal_session_changed;
  sigc::signal<void, const string&, const string&> signal_session_saved;
  sigc::signal<void, const vector<LASHProgram>&> signal_programs_changed;
  
private:
  
  void wait_for_sessions(const string& session);
  void really_stop_lashd();
  
  LASHServerInterface* create_server_interface(int timeout);
  bool check_running();
  
  string m_shm_path;
  volatile char* m_start_flag;
  volatile char* m_running;
  char m_old_running;
  bool m_send_delayed_start;
  bool m_running_outside;
  LASHServerInterface* m_lsi;
  lash_args_t* m_args;
  LASHProgramList m_plist;
};


#endif
