#ifndef DATA_STRUCTURES_SUBMISSION_CONTRACT_H_
#define DATA_STRUCTURES_SUBMISSION_CONTRACT_H_

#include <cstdio>
#include <cstdlib>

namespace homework {

// Invalid API use is fatal; the Google style guide disallows exceptions.
[[noreturn]] inline void FailContract(const char* message) {
  std::fputs(message, stderr);
  std::fputc('\n', stderr);
  std::abort();
}

}  // namespace homework

#endif  // DATA_STRUCTURES_SUBMISSION_CONTRACT_H_
