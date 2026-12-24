// std::make_pair for a tagMOD / ListerSet pair from list.obj.
// build: /EHs-c-
#include "fleet/list_s050.h"
#include <set>
#include <utility>

typedef std::set<LISTER_BUFFER *, LISTER_BUFFER::ListBufferSorter, UTCPoolAllocator<8, LISTER_BUFFER *> > ListerSet;

// A call in the original. With the body in sight, c2 sees that it does nothing for the dead temporary and drops it.
template<> void ListerSet::_Mybase::_Tidy();

// @ 0x101ce110 forced inline ??$?0AAPAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@AAPAUtagMOD@@$$QAV?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@1@PAPAX@Z no; inline ??$?0PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@$$QAU01@PAPAX@Z no; conv ??$?0AAPAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@AAPAUtagMOD@@$$QAV?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@1@PAPAX@Z dead=3; conv ??$?0PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@$$QAU01@PAPAX@Z dead=2; conv ??$?0AAPAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@AAPAUtagMOD@@$$QAV?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@1@PAPAX@Z align; frame align pad
template std::pair<tagMOD *, ListerSet> std::make_pair<tagMOD *&, ListerSet>(tagMOD *&, ListerSet &&);
