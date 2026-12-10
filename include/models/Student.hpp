#ifndef SIA_MODELS_STUDENT_HPP
#define SIA_MODELS_STUDENT_HPP

#include <string>

namespace sia {
namespace models {

struct Student {
    long long id = 0;
    std::string nim;
    std::string nama;
    std::string jenisKelamin;
    std::string tanggalLahir;
    std::string programStudi;
};

}  // namespace models
}  // namespace sia

#endif  // SIA_MODELS_STUDENT_HPP
