#ifndef SIA_REPOSITORY_STUDENT_REPOSITORY_HPP
#define SIA_REPOSITORY_STUDENT_REPOSITORY_HPP

#include <string>
#include <vector>

#include "db/Database.hpp"
#include "db/Statement.hpp"
#include "models/Student.hpp"

namespace sia {
namespace repository {

class StudentRepository {
public:
    explicit StudentRepository(db::Database& db);

    long long insert(const models::Student& student);
    bool update(const models::Student& student);
    bool remove(long long id);

    std::vector<models::Student> findAll() const;
    bool findById(long long id, models::Student& out) const;
    bool findByNim(const std::string& nim, models::Student& out) const;

private:
    static models::Student fromRow(db::Statement& stmt);

    db::Database& db_;
};

}  // namespace repository
}  // namespace sia

#endif  // SIA_REPOSITORY_STUDENT_REPOSITORY_HPP
