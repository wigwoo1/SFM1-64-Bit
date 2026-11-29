// Private diagnostic launcher for the owned disposable x86 reference probe.
// Observes exceptions without patching target code or consuming target VEH traps.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
void require(bool v,const char* text){if(!v)throw std::runtime_error(text);}
std::string quoted(const char* s){const std::string v=s;require(v.find('"')==std::string::npos,"argument quote");return "\""+v+"\"";}
int main(int argc,char** argv){try{
 require(argc>=4,"report and target executable with arguments required");std::ofstream log(argv[1]);require(bool(log),"diagnostic report");
 std::string command;for(int i=2;i<argc;++i){if(i!=2)command+=' ';command+=quoted(argv[i]);}
 STARTUPINFOA si{};si.cb=sizeof(si);PROCESS_INFORMATION process{};
 require(CreateProcessA(argv[2],command.data(),nullptr,nullptr,FALSE,DEBUG_ONLY_THIS_PROCESS|CREATE_NO_WINDOW,nullptr,nullptr,&si,&process)!=0,"debug launch");
 CloseHandle(process.hThread);bool initialBreakpoint=false;DWORD result=UINT32_MAX;
 for(;;){DEBUG_EVENT event{};if(!WaitForDebugEvent(&event,1000)){require(GetLastError()==ERROR_SEM_TIMEOUT,"debug wait");continue;}
 DWORD disposition=DBG_CONTINUE;
 if(event.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT){if(event.u.CreateProcessInfo.hFile)CloseHandle(event.u.CreateProcessInfo.hFile);CloseHandle(event.u.CreateProcessInfo.hThread);CloseHandle(event.u.CreateProcessInfo.hProcess);}
 else if(event.dwDebugEventCode==CREATE_THREAD_DEBUG_EVENT)CloseHandle(event.u.CreateThread.hThread);
 else if(event.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT){if(event.u.LoadDll.hFile)CloseHandle(event.u.LoadDll.hFile);}
 else if(event.dwDebugEventCode==EXCEPTION_DEBUG_EVENT){const auto& ex=event.u.Exception;const auto& record=ex.ExceptionRecord;
 if(record.ExceptionCode==EXCEPTION_BREAKPOINT&&!initialBreakpoint){initialBreakpoint=true;}
 else {disposition=DBG_EXCEPTION_NOT_HANDLED;
 if(record.ExceptionCode==EXCEPTION_ACCESS_VIOLATION||record.ExceptionCode==EXCEPTION_ILLEGAL_INSTRUCTION){
 log<<"code="<<std::hex<<record.ExceptionCode<<" chance="<<ex.dwFirstChance<<" address="<<uintptr_t(record.ExceptionAddress)<<" parameters="<<std::dec<<record.NumberParameters;
 for(DWORD i=0;i<record.NumberParameters;++i)log<<" "<<std::hex<<record.ExceptionInformation[i];log<<'\n';
 HANDLE thread=OpenThread(THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,event.dwThreadId);require(thread!=nullptr,"debug thread");WOW64_CONTEXT c{};c.ContextFlags=WOW64_CONTEXT_FULL|WOW64_CONTEXT_DEBUG_REGISTERS;
 require(Wow64GetThreadContext(thread,&c)!=0,"x86 context");CloseHandle(thread);
 log<<"EIP="<<std::hex<<c.Eip<<" ESP="<<c.Esp<<" EBP="<<c.Ebp<<" EAX="<<c.Eax<<" EBX="<<c.Ebx<<" ECX="<<c.Ecx<<" EDX="<<c.Edx<<" ESI="<<c.Esi<<" EDI="<<c.Edi<<" FLAGS="<<c.EFlags<<'\n';
 uint32_t words[32]{};SIZE_T bytes=0;if(ReadProcessMemory(process.hProcess,reinterpret_cast<void*>(uintptr_t(c.Esp)),words,sizeof(words),&bytes)){log<<"stack:";for(size_t i=0;i<bytes/4;++i)log<<" "<<std::hex<<words[i];log<<'\n';}
 log.flush();require(bool(log),"fault report flush");
 }}}
 else if(event.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT){result=event.u.ExitProcess.dwExitCode;log<<"exit="<<std::hex<<result<<'\n';ContinueDebugEvent(event.dwProcessId,event.dwThreadId,DBG_CONTINUE);break;}
 require(ContinueDebugEvent(event.dwProcessId,event.dwThreadId,disposition)!=0,"debug continue");
 }
 CloseHandle(process.hProcess);std::cout<<"target exit="<<std::hex<<result<<'\n';return result==0?0:1;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
