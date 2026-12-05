

#include <pl/core/ast/visitors/ast_validator.hpp>

#include <pl/core/ast/ast_node.hpp>

namespace pl::core {
    ASTValidator::Result ASTValidator::validate(const std::vector<std::shared_ptr<ast::ASTNode>> &ast) {
        this->m_validatedNodes.clear();

        // Other validator-specific cleanup:
        reset();

        visitTypeErasedNodes(ast);

        if(this->hasErrors()) {
            return Result::err(this->collectErrors());
        }
        return { };
    }

    Location ASTValidator::location() {
        return m_lastNode->getLocation();
    }
}