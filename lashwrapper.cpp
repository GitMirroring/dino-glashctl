#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <fcntl.h>

#include <glibmm.h>

#include "lashwrapper.hpp"
#include <signal.h>


using namespace Glib;
using namespace std;


LASHWrapper::LASHWrapper(int* argc, char*** argv) 
  : m_old_running(0), m_send_delayed_start(false), 
    m_running_outside(false), m_lsi(NULL), 
    m_plist(string(getenv("HOME")) + "/.glashctl_programs") {
  
  m_plist.signal_list_changed.connect(signal_programs_changed);
  
  m_args = lash_extract_args(argc, argv);
  
  // initialise the shared memory segment we are using to tell
  // the child process to start lashd (we can't use a pipe because
  // vte_terminal_forkpty() would close it)
  ostringstream oss;
  oss<<"/glashctl_"<<"vte_you_bastard_"
     <<(getenv("USER") == NULL ? "noone" : getenv("USER"))
     <<"_"<<getpid();
  m_shm_path = oss.str();
  cerr<<m_shm_path<<endl;
  int shm_fd = shm_open(m_shm_path.c_str(), O_RDWR | O_CREAT, 0600);
  if (shm_fd == -1)
    perror("Error opening shm file");
  if (ftruncate(shm_fd, 2) == -1)
    perror("Error truncating shm file");
  m_start_flag = (char*)mmap(NULL, 1, PROT_READ | PROT_WRITE, MAP_SHARED, 
			     shm_fd, 0);
  if (m_start_flag == MAP_FAILED)
    perror("Error mapping shm segment");
  shm_unlink(m_shm_path.c_str());
  *m_start_flag = 0;
  m_running = m_start_flag + 1;
  *m_running = 0;
  
  // check if lashd is already running
  if ((m_lsi = create_server_interface(0))) {
    m_send_delayed_start = true;
    m_running_outside = true;
  }
  
  // check if lashd has started or stopped a couple of times every second
  signal_timeout().connect(mem_fun(*this, &LASHWrapper::check_running), 100);
}


void LASHWrapper::start_lashd() {
  *m_start_flag = 1;
}


void LASHWrapper::stop_lashd() {
  
  /* This is how it works:
     - if there is no active session, just kill lashd
     - if there are active sessions, tell lashd to close them and wait
       until they are all closed, unless it takes too much time, in which
       case we just kill lashd anyway
  */

  if (!m_lsi || !m_lsi->has_session())
    really_stop_lashd();
  else {
    m_lsi->close_all_sessions();
    m_lsi->signal_session_changed.
      connect(mem_fun(*this, &LASHWrapper::wait_for_sessions));
    signal_timeout().
      connect(bind_return(mem_fun(*this, &LASHWrapper::really_stop_lashd), 
			  false), 10000);
  }
}


void LASHWrapper::restore_session(const string& dir) {
  if (m_lsi)
    m_lsi->restore_session(dir);
}


void LASHWrapper::save_session() {
  if (m_lsi)
    m_lsi->save_session();
}


void LASHWrapper::close_session() {
  if (m_lsi)
    m_lsi->close_session();
}


const vector<LASHProgram>& LASHWrapper::get_programs() const {
  return m_plist.get_programs();
}

  
void LASHWrapper::run_loop() {
  cout<<"\033[34;1mHello!\033[0m"<<endl;
  while (true) {
    sleep(1);
    if (*m_start_flag != 0) {
      *m_start_flag = 0;
      *m_running = 1;
      cout<<"\033[34;1mStarting LASH server...\033[0m"<<endl;
      system("lashd");
      cout<<"\033[34;1mLASH server exited.\033[0m"<<endl;
      *m_running = 0;
    }
  }
}


bool LASHWrapper::check_running() {
  if (m_running_outside) {
    if (m_send_delayed_start) {
      m_send_delayed_start = false;
      signal_lashd_started();
    }
    if (!m_lsi || !m_lsi->is_valid()) {
      m_running_outside = false;
      signal_lashd_stopped();
    }
  }
  else if (*m_running != m_old_running) {
    m_old_running = *m_running;
    if (*m_running == 0) {
      signal_lashd_stopped();
      delete m_lsi;
      m_lsi = NULL;
    }
    else {
      if (m_lsi || (m_lsi = create_server_interface(5)))
	signal_lashd_started();
    }
  }
  return true;
}


LASHServerInterface* LASHWrapper::create_server_interface(int timeout) {
  assert(m_lsi == NULL);
  m_lsi = new LASHServerInterface(m_args, "glashctl", timeout);
  if (!m_lsi->is_valid()) {
    delete m_lsi;
    m_lsi = NULL;
  }
  else {
    m_lsi->signal_session_changed.connect(signal_session_changed);
    m_lsi->signal_session_saved.
      connect(hide<0>(mem_fun(m_plist, &LASHProgramList::find_programs)));
  }
  return m_lsi;
}


void LASHWrapper::wait_for_sessions(const string& session) {
  /* If the session name is "" it means that there is no active session,
     so it's time to kill lashd. */
  if (session == "")
    really_stop_lashd();
}


void LASHWrapper::really_stop_lashd() {
  delete m_lsi;
  m_lsi = NULL;
  system("pkill lashd");
}
