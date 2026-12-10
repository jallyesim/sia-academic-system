#ifndef SIA_REPOSITORY_GRADE_REPOSITORY_HPP
#define SIA_REPOSITORY_GRADE_REPOSITORY_HPP

#include <string>
#include <vector>

#include "db/Database.hpp"
#include "db/Statement.hpp"
#include "models/Grade.hpp"

namespace sia {
namespace repository {

class GradeRepository {
public:
    explicit GradeRepository(db::Database& db);

    long long insert(const models::Grade& grade);
    bool update(const models::Grade& grade);
    bool remove(long long id);

    std::vector<models::Grade> findAll() const;
    bool findById(long long id, models::Grade& out) const;
    std::vector<models::Grade> findByMahasiswaId(long long mahasiswaId) const;
    std::vector<models::Grade> findByMataKuliahId(long long mataKuliahId) const;
    std::vector<models::GradeDetail> findAllDetails() const;

private:
    static models::Grade fromRow(db::Statement& stmt);
    static models::GradeDetail fromDetailRow(db::Statement& stmt);

    db::Database& db_;
};

}  // namespace repository
}  // namespace sia

#endif  // SIA_REPOSITORY_GRADE_REPOSITORY_HPP
