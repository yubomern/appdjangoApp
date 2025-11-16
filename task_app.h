#include  <iostream>
#include <string>

using namespace std;
std::string normalize(const std::string& v) {
    std::string out = v;
    if (!out.empty() && out.front() == '"' && out.back() == '"') {
        out = out.substr(1, out.size() - 2);
    }

    return out;
}

std::string normalizev2(const std::string& v) {
    std::string out = v;
    if (!out.empty() && out.front() == '\'' && out.back() == '\'') {
        out = out.substr(1, out.size() - 2);
    }
    return out;
}

int maintest()

{

 string name="""\"ayoub\"""";
 cout <<name <<endl;
cout << normalize(name)<<endl;
 cout <<name.front() << endl;
 cout <<name.back() <<endl; 
return 3;


}
