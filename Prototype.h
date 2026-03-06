#pragma once

#include <string>
#include <sstream>
#include <vector>
#include <map>

namespace wwiv {
  namespace sdk {
    class UserManager;
  }
}

class Prototype {

public:
  Prototype() = default;
  int run(int s);

private:
  std::map<std::string, std::vector<struct lastcaller_t *>> lastcallers;
  std::string wwiv_path;
  std::string system_name;
  std::string dat_area;
  std::string bbs_address;
};

