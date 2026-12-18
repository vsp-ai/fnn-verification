//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_ACTION_H
#define PLAJA_ACTION_H

#include <memory>
#include "model/ast/ast_element.h"
#include "model/using_parser.h"

/** Class of a *non-silent/non-null* action. */
class Action final: public AstElement {
private:
    std::string name;
    ActionID_type id; // Defaults to invalid null action.
public:
    explicit Action(std::string name, ActionID_type id = ACTION::nullAction);
    ~Action() override;
    DELETE_CONSTRUCTOR(Action)

    /* Getter. */

    [[nodiscard]] inline const std::string& get_name() const { return name; }

    [[nodiscard]] inline ActionID_type get_id() const { return id; }

    /* Override. */
    void accept(AstVisitor* astVisitor) override;
    void accept(AstVisitorConst* astVisitor) const override;
};

namespace ACTION { extern const std::string silentName; }

#endif //PLAJA_ACTION_H
