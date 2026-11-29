#include "CommandPolicy.h"
#include <cassert>
#include <iostream>
using namespace WexpCommandPolicy;
int main(){
    assert(classify("C5 HTTP GET https://example.com/CasePath",false).line=="C5 HTTP GET https://example.com/CasePath");
    assert(classify(" WIFI SCAN 5 ",true).line=="c5 WIFI SCAN 5");
    assert(classify("wifi scan5",true).action==Action::Remote);
    assert(classify("wifi scan5",false).action==Action::Native);
    assert(classify("MODE WEXP",false).action==Action::ModeWexp);
    assert(classify("m 26",true).action==Action::ModeWexp);
    assert(classify("mode wireless expander",false).action==Action::ModeWexp);
    assert(classify("mode wifi",true).action==Action::Native);
    assert(classify("exit",false).action==Action::Exit);
    assert(classify("EXIT",true).action==Action::Exit);
    assert(classify("exit extra",false).action==Action::Native);
    assert(classify("LS",false).action==Action::List);
    assert(classify("ls",true).action==Action::List);
    assert(classify("ls -l",true).action==Action::ListLong);
    assert(classify("ls -a",false).action==Action::ListAll);
    assert(classify("ls -Al",true).action==Action::ListAll);
    assert(classify("ls -la",true).action==Action::ListAll);
    assert(classify("ls -V",false).action==Action::Version);
    assert(classify("ls -x",true).action==Action::BadList);
    assert(classify("ALIAS",true).action==Action::Native);
    assert(classify("repeat 3 c5 ping",true).action==Action::Native);
    assert(classify("P",false).line=="P");
    assert(classify("p",false).line=="p");
    assert(classify("write Case Sensitive",false).line=="write Case Sensitive");
    assert(classify("C5 HOST",true).action==Action::Remote);
    assert(classify("help",true).action==Action::Native);
    assert(classify("   ",true).action==Action::Native);
    assert(classify("c5 ping",false).action==Action::Remote);
    std::cout<<"28 command policy assertions passed\n";
}
