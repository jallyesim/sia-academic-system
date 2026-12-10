#ifndef SIA_MODELS_COURSE_HPP
#define SIA_MODELS_COURSE_HPP

#include <string>

namespace sia {
namespace models {

struct Course {
    long long id = 0;
    std::string kode;
    std::string nama;
    int sks = 0;
    int semester = 0;
};

}  // namespace models
}  // namespace sia

#endif  // SIA_MODELS_COURSE_HPP
