#ifndef SIA_REPOSITORY_COURSE_REPOSITORY_HPP
#define SIA_REPOSITORY_COURSE_REPOSITORY_HPP

#include <string>
#include <vector>

#include "db/Database.hpp"
#include "db/Statement.hpp"
#include "models/Course.hpp"

namespace sia {
namespace repository {

class CourseRepository {
public:
    explicit CourseRepository(db::Database& db);

    long long insert(const models::Course& course);
    bool update(const models::Course& course);
    bool remove(long long id);

    std::vector<models::Course> findAll() const;
    bool findById(long long id, models::Course& out) const;
    bool findByKode(const std::string& kode, models::Course& out) const;

private:
    static models::Course fromRow(db::Statement& stmt);

    db::Database& db_;
};

}  // namespace repository
}  // namespace sia

#endif  // SIA_REPOSITORY_COURSE_REPOSITORY_HPP
