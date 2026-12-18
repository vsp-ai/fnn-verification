set(CEGAR_SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/restrictions_checker_cegar.cpp ${CMAKE_CURRENT_LIST_DIR}/restrictions_checker_cegar.h
    ${CMAKE_CURRENT_LIST_DIR}/search_statistics_cegar.cpp ${CMAKE_CURRENT_LIST_DIR}/search_statistics_cegar.h
    ${CMAKE_CURRENT_LIST_DIR}/predicates_structure.cpp ${CMAKE_CURRENT_LIST_DIR}/predicates_structure.h
    ${CMAKE_CURRENT_LIST_DIR}/variable_selection.cpp ${CMAKE_CURRENT_LIST_DIR}/variable_selection.h
    ${CMAKE_CURRENT_LIST_DIR}/spuriousness_result.cpp ${CMAKE_CURRENT_LIST_DIR}/spuriousness_result.h
    ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/policy_refinement.cpp ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/policy_refinement.h
    ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/split_refinement.cpp ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/split_refinement.h
    ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/interpolation_refinement.cpp ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/interpolation_refinement.h ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/interpolation_refinement_aux.h
    ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/fnn_refinement.cpp ${CMAKE_CURRENT_LIST_DIR}/policy_refinement/fnn_refinement.h
    ${CMAKE_CURRENT_LIST_DIR}/spuriousness_checker.cpp ${CMAKE_CURRENT_LIST_DIR}/spuriousness_checker.h
    ${CMAKE_CURRENT_LIST_DIR}/contextual_wp.cpp ${CMAKE_CURRENT_LIST_DIR}/contextual_wp.h
    ${CMAKE_CURRENT_LIST_DIR}/path_existence_checker.cpp ${CMAKE_CURRENT_LIST_DIR}/path_existence_checker.h
    ${CMAKE_CURRENT_LIST_DIR}/state_invariants.cpp ${CMAKE_CURRENT_LIST_DIR}/state_invariants.h
    ${CMAKE_CURRENT_LIST_DIR}/pa_cegar.cpp ${CMAKE_CURRENT_LIST_DIR}/pa_cegar.h
)