# Run-time Performance Comparison of Sparse-set and Archetype Entity-Component Systems
*[Louis Cox](https://louiscox.dev/) [^1], [Benjamin Williams](mailto:b.williams@staffs.ac.uk) [^1], Jay Vickers [^1], Davin Ward [^1] & Christopher Headleand [^1]*

*A paper submitted to [CGVC 2025](https://cgvc.org.uk/CGVC2025/)[^2], subject to peer-review & acceptance*

<p>
<img height="300" src="repo-assets/weave.jpg">
<img height="300" src="repo-assets/graph.jpg">
</p>


| | |
|---|---|
| **Note** | This repository contains the two prototype implementations mentioned in the paper. However, the underlying ECS engine, [Weave ECS](https://github.com/LouisCox14/Weave-ECS/), continues to be developed by [Louis Cox](https://louiscox.dev/). If you are interested in an optimal, implementation-agnostic ECS framework, you should [try it out](https://github.com/LouisCox14/Weave-ECS/)! |

[^1]: Staffordshire Games Institute; School of Digital, Technologies, Innovation and Business; University of Staffordshire, UK.
[^2]: The 43rd Computer Graphics & Visual Computing Conference (CGVC)

## Abstract
*Entity-Component System (ECS) architectures have emerged as a powerful alternative to traditional object-oriented solutions in video games and real-time simulations. However, different ECS implementations present distinct trade-offs between iteration speed and modification costs. Despite its growing adoption, a comparative analysis on the performance characteristics of ECS implementation types has yet to be conducted. This study compares the performance of two widely-used ECS implementations: sparse-set and archetype-based. To facilitate this, an implementation of each architecture was developed in C++20 and their performance was examined in terms of iteration speed and entity modification costs. The results show sparse-set ECSes enable cheaper entity modifications but scale poorly during iteration, while archetypes excel at large-scale iteration through cache efficiency but incur higher composition change costs. These findings provide valuable and actionable guidance for developers selecting ECS architectures for their specific applications.*

## GradEX Degree Show Awards
This paper is primarily based on an undergraduate thesis by [Louis Cox](https://louiscox.dev/), and the efforts taken in submission to CGVC 2025 have largely been formatting it into a full paper manuscript. This was undertaken by the co-authors of the paper. It is also worth noting that this project won a prize at [GradEX 2025](https://www.staffs.ac.uk/gradex), under the *Games Programming* category for the outstanding work of Louis.


## This repository
This repository serves as an open-source solution to the two ECS prototypes used in the paper. In our comparison, we compare sparse-set and archetype-based ECSes through two bespoke C++20 prototypes. These are contained in this repository.

By making this project public, we strongly encourage future work and collaboration in the field of Entity-Component Systems. Please reach out to us if you are interested in working together. The first co-author of this paper, *Benjamin Williams*, is contactable via email at [b.williams@staffs.ac.uk](mailto:b.williams@staffs.ac.uk).

## Paper details
As mentioned at the start of this document, this repository is an open-source project outlined in a paper submitted to CGVC2025. The details are listed below.

| Category | Detail |
|----------|-------|
| Title | Run-time Performance Comparison of Sparse-set and Archetype Entity-Component Systems
| Authors | L. Cox, B. Williams, J. Vickers, D. Ward & C. Headleand
| Venue | [The 43rd Computer Graphics & Visual Computing Conference](https://cgvc.org.uk/CGVC2025/) (CGVC'25)
| Publication Year | 2025
| Paper link | https://diglib.eg.org/items/6e291ae6-e32c-4c21-a89b-021fd9986ede
| DOI | [10.2312/cgvc.20251224](https://doi.org/10.2312/cgvc.20251224)


## License
The source code within this repository is released under the [MIT License](LICENSE).
