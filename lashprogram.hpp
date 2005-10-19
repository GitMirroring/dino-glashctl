#ifndef LASHPROGRAM_HPP
#define LASHPROGRAM_HPP

#include <string>
#include <vector>


using namespace std;


struct LASHProgram {
  string name;
  string dir;
  vector<string> args;
  bool good;
};


#endif
