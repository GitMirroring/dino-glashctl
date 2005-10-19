#ifndef LASHPROGRAMLIST_HPP
#define LASHPROGRAMLIST_HPP

#include <string>
#include <vector>

#include <sigc++/sigc++.h>

#include "lashprogram.hpp"


using namespace std;
using namespace sigc;


class LASHProgramList {
public:
  
  LASHProgramList(const string& filename = "");
  
  void find_programs(const string& session_dir);
  const vector<LASHProgram>& get_programs() const;
  
  sigc::signal<void, const vector<LASHProgram>&> signal_list_changed;
  
private:
  
  vector<LASHProgram> m_programs;
  string m_filename;
};


#endif
