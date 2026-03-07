#define WWIVPATH "."
//#include <core/datetime.h>
//#include <core/log.h>
//#include <core/strings.h>
//#include <core/stl.h>
#include <core/textfile.h>
#include <sdk/config.h>
#include <sdk/net/networks.h>
#include <sdk/msgapi/message_api_wwiv.h>
#include <sdk/msgapi/msgapi.h>
//#include <sdk/user.h>
//#include <sdk/usermanager.h>
#include <sdk/vardec.h>
#include <sdk/bbslist.h>
#include <sdk/subxtr.h>
#include <sdk/ssm.h>
//#include <OpenDoor.h>
#include <fmt/format.h>
#include "Prototype.h"
//#include "../inih/cpp/INIReader.h"
#ifdef _MSC_VER
#include <direct.h>
#else
#include <unistd.h>
#define _stricmp strcasecmp
#endif

#include <algorithm>
#include <memory>
#include <vector>
#include <fstream>

using namespace wwiv::core;
using namespace wwiv::strings;
using namespace wwiv::sdk;


std::filesystem::path fspath(WWIVPATH);
const auto& config = new wwiv::sdk::Config(fspath);
wwiv::sdk::Networks networks(*config);
wwiv::sdk::UserManager usermanager(*config);
wwiv::sdk::Subs subs(config->datadir(), networks.networks());

// copied mostly from wwiv/bbs/bbsutl1.cpp

/**
 * Describes the area code as listed in regions.dat
 * @param nAreaCode The area code to describe
 */
std::string describe_area_code(int nAreaCode) {
  TextFile file(FilePath(config->datadir(),"regions.dat"), "rt");
  if (!file.IsOpen()) {
    // Failed to open regions area code file
    return "";
  }

  std::string previous;
  std::string current;
  while (file.ReadLine(&current)) {
    const auto current_town = to_number<int>(current);
    if (current_town == nAreaCode) {
      return previous;
    }
    if (current_town == 0) {
      // Only set this on values that are town names and not area codes.
      previous = current;
    }
  }
  return "";
}

/**
 * Describes the Town (area code + prefix) as listed in the regions file.
 * @param nAreaCode The area code to describe
 * @param nTargetTown The phone number prefix to describe
 * @return the description for the specified area code.
 */
std::string describe_area_code_prefix(int nAreaCode, int nTargetTown) {
  const auto regions_dir = FilePath(config->datadir(), "regions");
  const auto filename = fmt::format("regions.{:03}",nAreaCode);
  TextFile file(FilePath(regions_dir, filename), "rt");
  if (!file.IsOpen()) {
    // Failed to open regions area code file
    return "";
  }

  std::string previous;
  std::string current;
  while (file.ReadLine(&current)) {
    const auto current_town = to_number<int>(current);
    if (current_town == nTargetTown) {
      return previous;
    }
    if (current_town == 0) {
      // Only set this on values that are town names and not area codes.
      previous = current;
    }
  }
  return "";
}

std::string ExpandFlags(int flags) {
  std::string s;
  if ( flags & XTRA_NET_AUTO_ADDDROP )  s = s + "AutoReq ";
  if ( flags & XTRA_NET_AUTO_INFO )  s = s + "AutoInfo ";
  return s;
}

wwiv::sdk::subboard_t find_sub(const wwiv::sdk::Subs& subs, const std::string& filename) {
        for (const auto& x : subs.subs()) {
                if (_stricmp(filename.c_str(), x.filename.c_str()) == 0) {
                        return { x };
                }
        }
        wwiv::sdk::subboard_t sub{};
        sub.storage_type = 2;
        return sub;


	//	return wwiv::sdk::subboard_t::nullopt;
	//return 0;
	//        return nullopt;
}

static std::string strip_annoying_stuff(std::string str) {
        std::stringstream ss;

        ss.str("");

        for (size_t i = 0; i < str.size(); i++) {
                if (str[i] == '\r') {
                        continue;
                }
                if (str[i] == '|') {
                        i += 2;
                        continue;
                }
		if (str[i] == '\0') {
		  i += 1;
		  continue;
		}
                ss << str[i];
        }

        return ss.str();
}

void subs_hosted_here() {
  for (const auto& sub : subs.subs()) {
    if (!sub.nets.empty()) {
      bool hosted_here=false;
      for (const auto& n: sub.nets) {
	if (n.host == 0) {
	  hosted_here=true;
	}
      }
      if (hosted_here) {
	fmt::print("{}\r\n",sub.name);
      }
    }
  }
}

int post_message(wwiv::sdk::subboard_t x,std::string& buffer, std::string title){
  fmt::print("Posting message to {}\r\n",x.name);
	auto msgapi = new wwiv::sdk::msgapi::NullLastReadImpl();
	wwiv::sdk::msgapi::MessageApiOptions opts;
	const auto& api = std::make_unique<wwiv::sdk::msgapi::WWIVMessageApi>(opts, *config, networks.networks(),msgapi);
	std::unique_ptr<wwiv::sdk::msgapi::MessageArea> area(api->CreateOrOpen(x, -1));
	auto msg = area->CreateMessage();
	auto& header = msg.header();
	auto daten = wwiv::core::DateTime::now();
	header.set_from_system(0);
	header.set_from_usernum(1);
	header.set_title(title);
	header.set_from("WWIV5 AutoSend");
	header.set_daten(daten.to_daten_t());
	msg.set_text(buffer);
	wwiv::sdk::msgapi::MessageAreaOptions area_options{};
	area_options.send_post_to_network = true;// set this true for live
	                                         // posting, false for testing
	                                         // on local
	area_options.add_re_and_by_line = false;
	std::filesystem::path cpath = std::filesystem::current_path();
	chdir(WWIVPATH);
	area->AddMessage(msg, area_options);
	chdir(cpath.c_str());
	//	fmt::print(buffer); // DEBUG output
	// end of post message
	return 1;
}

int Prototype::run(int s) {
  std::string buffer;
  if (!config->Load()) {
    printf("Unable to load config!\r\n");
    return -1;
  }

  networks.Load();
  int n = networks.size();
  printf("%d networks defined.\r\n",n);
  for (int i=0; i<n; i++) {
    printf("%d - %s\r\n",i,networks[i].name.c_str());
  }

  if (!subs.Load()) {
    printf("Unable to open subs. \r\n");
    return -1;
  }
  printf("%d subs defined.\r\n", subs.size());
  printf("Subs hosted here:\r\n");
  subs_hosted_here();

  //  if (s==1) return 0;

  // yellowpages post
  buffer.clear();
  buffer.append(fmt::format("|#2{:=^79}|#0\r\n",""));
  buffer.append(fmt::format("|#2{: ^88}|#0\r\n",fmt::format("|#1Subs hosted by: |#9{}|#2",config->system_name())));
  buffer.append(fmt::format("|#2{:-^79}|#0\r\n",""));
  for (const auto& x : subs.subs()) {
    bool hosted_here = false;
    if (!x.nets.empty()) {
	for (const auto& n : x.nets) {
	  if (n.host == 0 ) {
	    if (!hosted_here) {
	      buffer.append(fmt::format("|#2Sub name: |#3{}|#0\r\n",x.name));
	      hosted_here = true;
	    }
	    auto networkname = networks.networks().at(n.net_num).name;
	    buffer.append(fmt::format("|#2Network : |#3{:10.10}|#0   ",networkname));
	    buffer.append(fmt::format("|#2Sub Host: |#3{:5}|#0   ",networks.networks().at(n.net_num).sysnum));
	    buffer.append(fmt::format("|#2Sub Type: |#3{:7.7}|#0   \r\n",n.stype));
	  }
	}
    }
    if (hosted_here)  buffer.append(fmt::format("|#1{:-^79}|#0\r\n",""));  
  }
  post_message(find_sub(subs,"YELLOW"),buffer,fmt::format("Subs hosted on {}",config->system_name())); // if YELLOW not found, it goes nowhere.
  //  fmt::print(buffer);
  // end of yellowpages		  
  
  // -subslist
  for (const auto& x : subs.subs()) { // loop through all subs
    bool hosted_here = false;
    int total = 0;
    buffer.clear();
    buffer.append(fmt::format("|#2{:^79}|#0\r\n",fmt::format("Subscription List for \"{}\"",x.name)));
    if (!x.desc.empty()) {
      buffer.append(fmt::format("|#2Sub Description: {:62.62}",x.desc));
    }
    buffer.append(fmt::format("{:^79}\r\n",fmt::format("|#9Hosted by {}",config->system_name())));
    buffer.append(fmt::format("|#1{:=^79}|#0\r\n",""));
    if (!x.nets.empty()) {
      for (const auto& n : x.nets) { // loop through networks in sub.nets
	auto networkname = networks.networks().at(n.net_num).name;
	auto bbslist = BbsListNet::ReadBbsDataNet(networks.networks().at(n.net_num).dir);
	if (bbslist.empty()) {
	  printf("|#6Error opening bbsdata.net in %s\r\n", networks.networks().at(n.net_num).dir.c_str());
	  continue;
	}
	if (n.host == 0) { // sub is hosted here
	  hosted_here = true;
	  buffer.append(fmt::format("{:^105}\r\n",fmt::format("|#1Network:|#0 |#2{}|#0 |#1Sub Type:|#0 |#2{}|#0 |#1Sub Host:|#0 |#2{}|#0", networkname, n.stype, networks.networks().at(n.net_num).sysnum)));
	  if (n.category) {
	    buffer.append(fmt::format("{:^105}\r\n",fmt::format("|#1Flags:|#0 |#2{}|#0   |#1Category:|#0 |#2{}|#0",ExpandFlags(n.flags),n.category)));
	  } else {
	    buffer.append(fmt::format("{:^85}\r\n",fmt::format("|#1Flags:|#0 |#2{}|#0",ExpandFlags(n.flags))));
	  }
	  buffer.append(fmt::format("|#1{:-^79}|#0\r\n",""));
	  // Subscriber file path
	  std::string net_dir = networks.networks().at(n.net_num).dir;
	  std::string sub_file = net_dir + "n" + n.stype + ".net";
	  std::ifstream file(sub_file);
	  if (!file.is_open()) {
	    printf("Error: Unable to open subscriber file: %s\r\n", sub_file.c_str());
	    continue;
	  }
	  std::string line;
	  buffer.append(fmt::format("|#7{:>6}|#0 |#7{:^30.30}|#0 |#7{:28.28}|#0 |#7{:12.12}|#0\r\n","Node","BBS Name","City","Phone Number"));
	buffer.append(fmt::format("|#9{:-^6}|#0 |#9{:-^30}|#0 |#9{:-^28}|#0 {:-^12}|#0\r\n","","","",""));
	  int count=0;
	  while (std::getline(file, line)) {
	    std::string trimmed = wwiv::strings::StringTrim(line);
	    if (trimmed.empty()) continue;
	    int target_sysnum = std::stoi(trimmed);
	    bool found = false;
	    for (const auto& b : bbslist.node_config()) {
	      if (b.second.sysnum == target_sysnum) {
		const auto phone_prefix = fmt::format("{}{}{}", b.second.phone[4], b.second.phone[5], b.second.phone[6]);
		std::string description = describe_area_code_prefix(to_number<int>(b.second.phone),to_number<int>(phone_prefix));
		if (description.empty()) {
		  description = describe_area_code(to_number<int>(b.second.phone));
		}
		description = stripcolors(description);
		buffer.append(fmt::format("|#3{:>6}|#0 |#3{:30.30}|#0 |#3{:28.28}|#0 |#3{:12}|#0\r\n", b.second.sysnum, b.second.name, description,b.second.phone));
		found = true;
		count++;
		total++;
		break;
	      }
	    }
	  }
	  buffer.append(fmt::format("|#9{:-^6}|#0 |#9{:-^30}|#0 |#9{:-^28}|#0 {:-^12}|#0\r\n","","","",""));
	  buffer.append(fmt::format("       |#2{} systems|#1: |#3{}\r\n",networkname,count));
	  buffer.append(fmt::format("|#1{:-^79}|#0\r\n",""));
	  file.close();
	}

      }
      buffer.append(fmt::format("|#2 Total systems: |#3{}\r\n",total));      
      if (hosted_here) {
	post_message(x, buffer,fmt::format("Subscription List for {}",x.name));
      }
    }
  }
  // end of -subslist

  //  pattern for using ssm. oops! :)
  //  std::string message = "Hello there!\r\n";
  // auto ssm = new wwiv::sdk::SSM(*config,usermanager);
  //      send_local( usernum, string);
  //  ssm->send_local(1, message.c_str());
  //     send_remote( network, sysno, from_userno, userno, string);
  // ssm->send_remote(networks[0].networks().at(0), 61, 1, 1, "hello!");

  return 0;
}
