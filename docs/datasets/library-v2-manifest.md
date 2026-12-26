# Library v2 — Phase-1 Prepared Manifest

Prepared 2026-12-26 with the Cordon dataset tool (`tools/dataset.cor`): Project Gutenberg
header/footer cut at the `*** START/END OF THE PROJECT GUTENBERG` markers, CRLF→LF,
bytes outside printable ASCII + newline dropped (tabs→spaces), runs of 3+ newlines
collapsed to 2. Case and punctuation preserved.

**Files prepared:** 104  |  **Raw bytes:** 91,990,546  |  **Prepared bytes:** 88,647,969

## Dedupe verification

- No prepared file's SHA-256 matches the frozen evaluation corpora — heldout
  `1fbc3321…` (The Time Machine) or audit `410064df…` (A Christmas Carol). Absolute exclusion holds.
- No prepared file's SHA-256 matches the existing library (`real-library.txt`, `cb1c0c40…`),
  and no two prepared files share a hash (no internal duplicates).
- PG-id intersection between these 104 files and the 60 existing library books: **empty**.
- Advisory content check: a 160-byte slice from the middle of each prepared file was searched
  verbatim in `real-library.txt` — 0 hits. No content overlap with the existing library.
- Dedupe verdict for every row below is therefore **unique**.

## Totals by domain (prepared bytes)

| Domain | Files | Prepared bytes |
|---|---:|---:|
| fiction | 27 | 24,599,388 |
| reasoning | 14 | 9,585,829 |
| dialogue | 10 | 1,759,915 |
| science | 14 | 14,429,970 |
| history | 13 | 17,233,234 |
| law | 7 | 5,849,740 |
| letters | 8 | 10,687,089 |
| medicine | 3 | 1,101,308 |
| poetry | 7 | 1,931,045 |
| reference | 1 | 1,470,451 |
| simple-prose | 0 | 0 |
| computing | 0 | 0 |
| **total** | **104** | **88,647,969** |

simple-prose and computing have no phase-1 Project Gutenberg texts: the Tatoeba CC0
sentences (`eng_sentences_CC0.tsv.bz2`, simple-prose) are a compressed TSV, not plain
prose, and the computing candidates are non-PG sources; both are handled outside this pass.

## Files

| File | PG id | Title | Domain | Era | Raw bytes | Prepared bytes | SHA-256 (prepared) | Dedupe |
|---|---:|---|---|---|---:|---:|---|---|
| pg1.txt | 1 | The Declaration of Independence | law | 18th c. | 30,835 | 10,694 | 725c06ee5f8401ab46374386efd8088e853bc9d1eae44f09550205c952b40f39 | unique |
| pg5.txt | 5 | The United States Constitution | law | 18th c. | 48,326 | 28,256 | 7b2aebac23c12ff1bead8b11c35acd90f4b76065d87b93920ee5f8f5f550598a | unique |
| pg18.txt | 18 | The Federalist Papers | law | 18th c. | 1,213,410 | 1,188,214 | 23029a4bd3202ebc886d1381714097e38c51b67dc0d3b76c690a166759711d5f | unique |
| pg19.txt | 19 | The Song of Hiawatha (Longfellow) | poetry | 19th c. | 215,771 | 191,440 | a6d161defccd0b86b94db3cc9a9472f0828840c9a104d828e1297d25495121ce | unique |
| pg21.txt | 21 | Three Hundred Aesop's Fables | fiction | ancient (trans. 19th c.) | 272,338 | 244,598 | 129509ca4e066b3d3e323d3c9358f7ade1d8081f8908301addc97721f7855017 | unique |
| pg26.txt | 26 | Paradise Lost (Milton) | poetry | 17th c. | 491,461 | 469,359 | 40e9064b5113538ae679b729907573c80f9992d3611a9c6354ead2a245542af3 | unique |
| pg147.txt | 147 | Common Sense (Paine) | law | 18th c. | 148,539 | 128,218 | 23e3fefa17eef1705627dcea6aec38a928f33a5ea14c145720d751d7a1195a4d | unique |
| pg155.txt | 155 | The Moonstone (Collins) | fiction | 19th c. | 1,135,528 | 1,076,127 | f11a2d78157a511cd629794c5f8794d9d6bb36371a4061e8c0de611c95a61d85 | unique |
| pg205.txt | 205 | Walden (Thoreau) | reasoning | 19th c. | 667,957 | 642,074 | 0a9274c14daab7cd00496b02045206b065368cfe0a572cd0bb181fc9ac5399b2 | unique |
| pg236.txt | 236 | The Jungle Book (Kipling) | fiction | 19th c. | 303,640 | 273,658 | 5bdb894e1aabbc0d44ce0e247cb0bfc746c74671b581a80d21bc21ec643da05c | unique |
| pg246.txt | 246 | The Rubaiyat of Omar Khayyam (FitzGerald trans.) | poetry | 12th c. (trans. 19th c.) | 90,380 | 69,172 | e1d5bc10137490e2de19a29b92cadd6a694dca20504f76eb4885a6be8cb81160 | unique |
| pg269.txt | 269 | Beasts and Super-Beasts (Saki) | fiction | 20th c. | 392,717 | 356,543 | c06d03d90140edc2c8ec8403b35d7a2793fd141729710cc946fd76b0d899b398 | unique |
| pg284.txt | 284 | The House of Mirth (Wharton) | fiction | 20th c. | 777,957 | 733,240 | 6225fafbb1f7c8ce4b94e80ec0442075e2bd169fe40dec9e2cd848234531fdb7 | unique |
| pg503.txt | 503 | The Blue Fairy Book (Lang) | fiction | 19th c. | 774,737 | 734,310 | 49f418e8be80ab5db05e64e47d9003779fd7002dfde7837f831e7dc1c7b39d00 | unique |
| pg507.txt | 507 | Adam Bede (Eliot) | fiction | 19th c. | 1,228,196 | 1,154,688 | cb19cd593d5f34fd34d7cb801d5d405d706b2300e0c5ed421f1f92c742e6b98f | unique |
| pg540.txt | 540 | The Red Fairy Book (Lang) | fiction | 19th c. | 696,582 | 653,149 | a060f746702a53341d05bc886d76eb3344bca1da57f46b905f2981be39e2fb9b | unique |
| pg575.txt | 575 | Essays or Counsels, Civil and Moral (Bacon) | reasoning | 17th c. | 324,388 | 303,329 | 7bf42e497fd1631b1a57242e33b1e8d541e99d08c3264b30fa9110fc72cc156d | unique |
| pg583.txt | 583 | The Woman in White (Collins) | fiction | 19th c. | 1,419,450 | 1,356,273 | ffc400a902b48ed6bf1b0e6dc19335c01b92eb8ddd64f1834b28b53df025dd61 | unique |
| pg731.txt | 731 | Decline and Fall of the Roman Empire, Vol. 1 (Gibbon) | history | 18th c. | 1,820,548 | 1,787,580 | 336ffffa84599bd0a57e69435d16d8bf1130a929263394cc3a2af7c488c9c83f | unique |
| pg732.txt | 732 | Decline and Fall of the Roman Empire, Vol. 2 (Gibbon) | history | 18th c. | 2,002,534 | 1,970,362 | 8ded02570aa87856ecb0223dbe0beffdb353193f0d67a43a387aa9af04fab90c | unique |
| pg790.txt | 790 | Lady Windermere's Fan (Wilde) | dialogue | 19th c. | 141,147 | 117,611 | 82e956b3fb5a2c6254d5667e9ed9700bde720ea0e965c9e81448248c5c3d62b0 | unique |
| pg815.txt | 815 | Democracy in America, Vol. 1 (Tocqueville) | law | 19th c. | 1,151,189 | 1,123,110 | 03ff0265a33d4e8560a948e1c003ab88368a442885e6ed637d85131ab1ac88d9 | unique |
| pg844.txt | 844 | The Importance of Being Earnest (Wilde) | dialogue | 19th c. | 141,840 | 118,890 | 4cfd6c1620bbb0b8eb88775d3c38d2bf1359737cfaa2df7ca52b3465fc6dcc26 | unique |
| pg944.txt | 944 | The Voyage of the Beagle (Darwin) | science | 19th c. | 1,227,345 | 1,205,018 | 5f774abf8177cbda155be15a402f3bbbb6e006010ce9878b52c8fa0fcf42618f | unique |
| pg969.txt | 969 | The Tenant of Wildfell Hall (A. Bronte) | fiction | 19th c. | 995,080 | 935,844 | 42f77d30ca57f07148e8db90161d7227b821896ae7a29c2e14116642bfd5dd39 | unique |
| pg1004.txt | 1004 | Divine Comedy (Dante, Longfellow trans.) | poetry | 14th c. (trans. 19th c.) | 709,055 | 668,816 | 82375f30479fe83681cac559953b982e23fc31362eae96b0d3ec58e8536bab88 | unique |
| pg1039.txt | 1039 | Missionary Travels in South Africa (Livingstone) | history | 19th c. | 1,770,372 | 1,746,629 | 052d4a5829f179a96bdff917061a52db6a2ee226e4f51c0df9a60403633a1e09 | unique |
| pg1041.txt | 1041 | Shakespeare's Sonnets | poetry | 17th c. | 119,936 | 97,568 | 509261a805f9df6a1cdabf65af34051a35afea9abc2dacf80f28e3484819528d | unique |
| pg1228.txt | 1228 | On the Origin of Species (Darwin) | science | 19th c. | 970,611 | 945,450 | ef6b05274354b4ba6df2d9c3403969b86de7500a16560be79c99fcb860ce97c2 | unique |
| pg1408.txt | 1408 | The Natural History of Selborne (White) | science | 18th c. | 519,454 | 493,197 | 5546688f0cd5ac1a63e41ec24d3733fb30467e591269a8b1eb63652324f6f9aa | unique |
| pg1468.txt | 1468 | History of England, Vol. 1 (Macaulay) | history | 19th c. | 1,382,181 | 1,359,235 | 99f9c64e92c50273922c59a1d583fa0a7dfa2772382de73637cb2fbd7a643e32 | unique |
| pg1595.txt | 1595 | Whirligigs (O. Henry) | fiction | 20th c. | 467,570 | 426,656 | 0933114a10bd7c3f2152ff88f732c1fdce2cdd8c31e2fa763e0391f4de6aaecf | unique |
| pg1754.txt | 1754 | The Sea-Gull (Chekhov) | dialogue | 19th c. | 125,195 | 103,104 | cf94aa0f41284a2348fdd3532b47579aa39ea3c72e128d56a849c7cc677e51d6 | unique |
| pg1858.txt | 1858 | Plain Tales from the Hills (Kipling) | fiction | 19th c. | 432,238 | 405,854 | 9ba74d6cd5667ae27ecaff205eba56949295772d88c51926c02ec3c5567af444 | unique |
| pg1906.txt | 1906 | Erewhon (Butler) | fiction | 19th c. | 492,581 | 467,973 | a30271b9d3878ceaf9c96c5cda1216df4a46bc02a136e16ea8e0c92ebcb1e123 | unique |
| pg2084.txt | 2084 | The Way of All Flesh (Butler) | fiction | 20th c. | 917,657 | 881,223 | 705fac65ddc6fae33568b301b2d635d2148e047a9e095087aa5c4316761e1060 | unique |
| pg2199.txt | 2199 | The Iliad (Homer, Butler prose trans.) | fiction | c. 8th c. BC (trans. 19th c.) | 928,957 | 898,137 | 4fd3a673f9367f3e92cc410124c3e3beaf54d6bfaa43c647e9baf0c67a63ad38 | unique |
| pg2300.txt | 2300 | The Descent of Man (Darwin) | science | 19th c. | 1,909,144 | 1,861,925 | 05edb29126f372c911cb253da9e85c09c899ad9aed6e1eedfcd2ce7ba932a8b5 | unique |
| pg2542.txt | 2542 | A Doll's House (Ibsen) | dialogue | 19th c. | 169,080 | 143,805 | be5a64afec86da03b221846ad1200870de0fe0881fe73ff0d707c9c9c09d9edc | unique |
| pg2776.txt | 2776 | The Four Million (O. Henry) | fiction | 20th c. | 322,539 | 289,974 | 57a419de71e2b9446d14237a9e22b3fe967cdeacfe9d69560932790da799106d | unique |
| pg2781.txt | 2781 | Just So Stories (Kipling) | fiction | 20th c. | 186,062 | 157,881 | a5bc5452e36fa43e0b46fd7a50067983976847f0c924205285afeea183687a88 | unique |
| pg2931.txt | 2931 | Evidence as to Man's Place in Nature (Huxley) | science | 19th c. | 121,748 | 101,430 | ed8e8c7a2593fa0e2c65afdc86141ee894d4e28cbd84ab05bafa43a6e5cf9874 | unique |
| pg3090.txt | 3090 | Complete Short Stories (Maupassant) | fiction | 19th c. | 2,820,666 | 2,726,164 | 05d300e7da4ea4ce90ba1bc1d45e1623ff979040bfbf3bda38857a075d48fade | unique |
| pg3253.txt | 3253 | Papers and Writings of Abraham Lincoln, Complete | law | 19th c. | 3,220,626 | 3,166,420 | ae0a11d1b432ee4eedfffb5d63f78c97047e29463487fa545dbe48025afa353f | unique |
| pg3435.txt | 3435 | The Thousand Nights and a Night, Vol. 1 (Burton trans.) | fiction | medieval (trans. 19th c.) | 982,573 | 956,156 | e16ee210a5c31a64be50323eaf5ad867facd5b5e5d56499a2dd5874b524cc4cb | unique |
| pg3600.txt | 3600 | Essays of Michel de Montaigne, Complete | reasoning | 16th c. | 3,105,655 | 3,043,537 | 5654a954f6c10c06c33608e00d4e786c2424debd05c414d12e330e0ee9b88584 | unique |
| pg3618.txt | 3618 | Arms and the Man (Shaw) | dialogue | 19th c. | 166,321 | 142,722 | 1b483470bf1b5e7c58a9452155e2b5bf15e7b771b068e2b07707908e49299b97 | unique |
| pg3688.txt | 3688 | The Chronicles of Clovis (Saki) | fiction | 20th c. | 332,827 | 310,534 | 388f626b5b76f3680cbf6c412937d3e13ac68b5950400fcbe75f4df64c669269 | unique |
| pg3825.txt | 3825 | Pygmalion (Shaw) | dialogue | 20th c. | 215,094 | 189,022 | 07593048792cadf285afe4b3beed108f572cc763817647c40935ceda4312a3db | unique |
| pg4200.txt | 4200 | The Diary of Samuel Pepys, Complete | letters | 17th c. | 6,800,848 | 6,711,185 | dd98aea6e9be1d541a76a9eebe397dd51b34e1e8a3f245412ea7e851f699b135 | unique |
| pg4276.txt | 4276 | North and South (Gaskell) | fiction | 19th c. | 1,054,663 | 991,255 | b3a95a469a921a96d87c81f71e478bbdf195492d97fa970482ad01b759d15954 | unique |
| pg4583.txt | 4583 | Dialogues Concerning Natural Religion (Hume) | dialogue | 18th c. | 236,874 | 216,303 | f52e75ed0bc47a43b03b95a76feb3a064fd32aa864a4ec8c9ddb6bfdf2719982 | unique |
| pg4724.txt | 4724 | Three Dialogues (Berkeley) | dialogue | 18th c. | 230,031 | 208,252 | 8c1749f1d7dc71f6be6ec0d52c10b9b4e3a30b6ecfd2be4ae5ce37c50e0bbe83 | unique |
| pg4763.txt | 4763 | The Game of Logic (Carroll) | reasoning | 19th c. | 139,522 | 117,470 | 5a603acfc15812b2de6238d5d931f5c6540358b0dbb14aa0f5ac3fc1c64b2bc4 | unique |
| pg5018.txt | 5018 | State of the Union Addresses | law | 18th-20th c. | 225,081 | 204,828 | a1950c96f3b52d7c887e899f1995cd034a48177d7cb589802c94edc1cbd9513a | unique |
| pg5116.txt | 5116 | Pragmatism (James) | reasoning | 20th c. | 330,371 | 309,245 | 7151687624a0a079a97300e1d25b26a51c9d1b35d6b3012fa2f3b47c84354c47 | unique |
| pg5891.txt | 5891 | Travels in West Africa (Kingsley) | history | 19th c. | 1,097,558 | 1,075,116 | 627934dd8ffaf3beb0cbe09840db2d92adc9334a370d9dc73a69c89f99a54650 | unique |
| pg5998.txt | 5998 | Waverley (Scott) | fiction | 19th c. | 1,285,008 | 1,235,873 | aa910070f23c15fb8eeaddf750cfbdfdd9bf3bfd3bcadbd42b09a8414303a7db | unique |
| pg6322.txt | 6322 | Personal Narrative, Vol. 1 (Humboldt) | science | 19th c. | 1,278,420 | 1,255,980 | a5cbed8fa7aeb859c0f77fcdb7d3ef2da626eaac1b5e3760980345ab4b9926a0 | unique |
| pg7014.txt | 7014 | Personal Narrative, Vol. 2 (Humboldt) | science | 19th c. | 1,262,002 | 1,240,010 | 48db9d6accb05642dd752900f670d0d9931cdd44c92882b0270ed58d750f07e4 | unique |
| pg7254.txt | 7254 | Personal Narrative, Vol. 3 (Humboldt) | science | 19th c. | 1,066,802 | 1,043,015 | e54c4a7847e14cbe41ed80e2638f442c24e7eb26eefc5f3e8bb397c4501fe15e | unique |
| pg7439.txt | 7439 | English Fairy Tales (Jacobs) | fiction | 19th c. | 355,601 | 324,878 | 6b2029276b4f536810b663d2ced200f58e2ab7bbd2b22bc265b25513c48ed8cb | unique |
| pg7986.txt | 7986 | Plays by Chekhov, Second Series | dialogue | 19th c. | 419,036 | 382,555 | d62d0695dea5c79e2744631e42168c859f65eda33526480c1e8ea3dc0b817133 | unique |
| pg8121.txt | 8121 | Ghosts (Ibsen) | dialogue | 19th c. | 159,893 | 137,651 | a29df1045dcd530899bbb6a9f66161ee0a68fa2d8b5bf1323fc23b2e81c1d37f | unique |
| pg9182.txt | 9182 | Villette (C. Bronte) | fiction | 19th c. | 1,153,758 | 1,096,398 | 322aa5f8ead14080f44b46fd43c2f75bc8bbc869181042947ffcb59a083ce5f6 | unique |
| pg9662.txt | 9662 | An Enquiry Concerning Human Understanding (Hume) | reasoning | 18th c. | 373,357 | 352,058 | 2455dfd47e69e2450e2b9eb73927429d8e854615b91370d2ad83e91b747c2edc | unique |
| pg10636.txt | 10636 | The Travels of Marco Polo, Vol. 1 | history | 13th c. | 2,345,876 | 2,267,023 | c5699a38bbc022f187b7745ca2af560e277caea72ac2b87495b99ed1100d2595 | unique |
| pg10681.txt | 10681 | Roget's Thesaurus | reference | 19th c. (1911 ed.) | 1,519,290 | 1,470,451 | 7e466a2f31962235cd434cf11d4af977901b7096a35cefdf9a312dde1c578ea9 | unique |
| pg11224.txt | 11224 | Utilitarianism (Mill) | reasoning | 19th c. | 183,521 | 163,333 | f4a5d7ca8df24ad2f1b956d692cfb2f46ef0f44a653957fa9399b4f2eda3354d | unique |
| pg12242.txt | 12242 | Poems by Emily Dickinson, Three Series | poetry | 19th c. | 206,765 | 179,091 | 32cc5c8787a26aaef2c7f6835390b77a07ef286f15a5c642736b5a0181e5e524 | unique |
| pg13916.txt | 13916 | Journal of Marie Bashkirtseff (From Childhood to Girlhood) | letters | 19th c. | 126,043 | 104,791 | c4a7b1059c43e4f68be2484d6641ac1aaf88ee7077a80651f0fe61917cfa81fc | unique |
| pg14241.txt | 14241 | More English Fairy Tales (Jacobs) | fiction | 19th c. | 353,558 | 330,102 | 2d128de050400453a843c10bf015ad75172e5945b755621a34629189a69b9e3a | unique |
| pg14474.txt | 14474 | The Chemical History of a Candle (Faraday) | science | 19th c. | 246,936 | 225,079 | 9e779e5aeb40aab0b6be7d0280c262f75580d56548e5b1d4a426f5cb749e67d5 | unique |
| pg14517.txt | 14517 | Montcalm and Wolfe (Parkman) | history | 19th c. | 1,801,621 | 1,767,772 | 62fe4ef5622e2e5748b18868687b8766f0b6ca7832dedcb92c6888333b48e5b3 | unique |
| pg14565.txt | 14565 | Cosmos, Vol. 1 (Humboldt) | science | 19th c. | 1,132,849 | 1,106,523 | 4204747538e8f4dfa1a46e556a08888f5feb5eb851c624c9f7d61a9f8f4190cc | unique |
| pg15537.txt | 15537 | The Reign of Henry the Eighth, Vol. 1 (Froude) | history | 19th c. | 1,262,257 | 1,238,434 | ec70c8ac490deaf384d297f48aa3e015ad1403baa7f43490fd4af02376e33540 | unique |
| pg16623.txt | 16623 | Letters of a Woman Homesteader (Stewart) | letters | 20th c. | 281,106 | 259,772 | 901cff9444054e3949ac5a5d41afca386a09b05c109b548693b051ba71f158ca | unique |
| pg16643.txt | 16643 | Essays (Emerson) | reasoning | 19th c. | 567,493 | 544,798 | 34d58b9e88939808caf47175c550f9bb0a66b1b83b45d2fb758dbe1fc21d8ea0 | unique |
| pg17037.txt | 17037 | History of the English People, Vol. I (Green) | history | 19th c. | 522,881 | 501,842 | 75fc4f0f963b0ca230a86d8463cc18ca36e7e87b32306543640fd49bb73467ad | unique |
| pg17366.txt | 17366 | Notes on Nursing (Nightingale) | medicine | 19th c. | 286,160 | 264,137 | 487a2401e609defba156be657a0d21cbefe62460571862a35ebfcdbed394c200 | unique |
| pg17684.txt | 17684 | Life of Lord Byron, Vol. 1 (Moore; letters interleaved) | letters | 19th c. | 596,293 | 573,200 | 9cd4c1f0a04970844c43aecbc4b0e442c00ba4e06dbd65ec10244ae0f408dd64 | unique |
| pg23684.txt | 23684 | Poems Published in 1820 (Keats) | poetry | 19th c. | 277,812 | 255,599 | d6f4a652df181963848cf1e3e038c2b389722aa0f21e5841a2b7955d2ac64563 | unique |
| pg27942.txt | 27942 | A System of Logic (Mill) | reasoning | 19th c. | 2,513,913 | 2,475,121 | 009bce2227625f3258c2025d9f7763c666650e2aa0de12bde36d83b9fba4421a | unique |
| pg27943.txt | 27943 | The Home Medical Library, Vol. 1 | medicine | 20th c. | 397,021 | 373,674 | 4ca3ca29a935396c7c217eb3bfc2e4bcb8677cd86c966db6ba5dff52a7eff7fe | unique |
| pg28696.txt | 28696 | Symbolic Logic (Carroll) | reasoning | 19th c. | 471,304 | 442,984 | 6edc310334e66580c52551f4718309f40450f11db993140a6566e8e5530bd1b4 | unique |
| pg32250.txt | 32250 | Red Cross Text-Book on Home Hygiene and Care of the Sick | medicine | 20th c. | 487,586 | 463,497 | e2f209b69770bcfc1531e56af2164c47916b20722b44a623f6d822259308b205 | unique |
| pg32571.txt | 32571 | Hans Andersen's Fairy Tales, First Series | fiction | 19th c. | 315,386 | 292,648 | 20310dc5e204174a3d9b66bd06f684b1f316dba8bffa85b251dc7f074ed442d8 | unique |
| pg33093.txt | 33093 | The Path-Way to Knowledg (Recorde) | reasoning | 16th c. | 291,635 | 269,225 | d3bbc60f2c018adbc53e15168a756d3224d5cbc9ea8b001f5163cda5ade266e2 | unique |
| pg33224.txt | 33224 | Principles of Geology (Lyell) | science | 19th c. | 2,649,376 | 2,616,381 | 0a0804d2b3a7bebbb16c7408eb46e5e2ad67e22a68797d348ff7f947769282f9 | unique |
| pg33504.txt | 33504 | Opticks (Newton) | science | 18th c. | 596,299 | 574,402 | 87fb7ab1afb5108867f7deda80dac669c6f2a94bac7564a013c2a2624ac44db6 | unique |
| pg33757.txt | 33757 | The Elements of Botany (Asa Gray) | science | 19th c. | 572,076 | 545,447 | 5e4ba7341f80c867812946e7d308d1c09d00bb546d12de301182660be6d63fc4 | unique |
| pg34123.txt | 34123 | Familiar Letters of John and Abigail Adams | letters | 18th c. | 988,215 | 959,200 | f190d3c5f193d980386027b1c09ee983682c3db1da7979124ec1658041c1dba9 | unique |
| pg34901.txt | 34901 | On Liberty (Mill) | reasoning | 19th c. | 331,030 | 310,685 | 09af6a46a27214376353e19069d0870b71e59ee47f125145d946327328a57805 | unique |
| pg35698.txt | 35698 | Letters of John Keats | letters | 19th c. | 826,316 | 799,578 | 0d1c06cfac21e8f2a1d35fd9185f417d51b84044482ae3f341f100980ec98d2a | unique |
| pg39655.txt | 39655 | History of England, Vol. III (Froude) | history | 19th c. | 972,193 | 946,921 | 25f956b65a180a7884b6eabce6d68b804323bdb371bb4fed3d5d1288d2343d97 | unique |
| pg42078.txt | 42078 | The Letters of Jane Austen | letters | 19th c. | 458,158 | 434,478 | 3d7cb0d2b3b794479629ac9ad512118182ba3f23bf8e7085472e929cf8383355 | unique |
| pg54300.txt | 54300 | Marks' First Lessons in Geometry | reasoning | 19th c. | 150,163 | 125,178 | bab6e375e0de7adf87797c18d8afbd81442c6d72d986bb6d2828764f6f55e7b7 | unique |
| pg56989.txt | 56989 | Ornithological Biography, Vol. 1 (Audubon) | science | 19th c. | 1,247,978 | 1,216,113 | 8cf0ea0960645385b68a12e31a5ec8bb51056666f0d3558186c8126de6c3dd54 | unique |
| pg57333.txt | 57333 | Short Stories (Chekhov, PG compilation) | fiction | 19th-20th c. | 5,352,205 | 5,289,252 | e8e69831f7f2018c686959a199147296a6d612124da66b0cc9d086e581675888 | unique |
| pg59755.txt | 59755 | History of the Conquest of Mexico, Vol. 1 (Prescott) | history | 19th c. | 817,751 | 786,222 | 0b06e1f59e8f7c624fae2a3d48d4bb570b531e119c92ccd657efab99496f745c | unique |
| pg60908.txt | 60908 | A Diary from Dixie (Chesnut) | letters | 19th c. | 888,457 | 844,885 | 596dcb0d68b6b47edac38c3e034c7d1cfa9eb6901597d246077c1321151883e1 | unique |
| pg66812.txt | 66812 | The Lake Regions of Central Africa, Vol. 1 (Burton) | history | 19th c. | 890,848 | 854,504 | 22b49db3550a2ad16a7e7a262894b7da7a6b15af43047ba5755180e9519f5daf | unique |
| pg66813.txt | 66813 | The Lake Regions of Central Africa, Vol. 2 (Burton) | history | 19th c. | 967,674 | 931,594 | 783369d31680a4f16c920abfae0d3dd07ba7e7b4bfedcf982b567e451b7dc944 | unique |
| pg68662.txt | 68662 | Elements of Arithmetic (De Morgan) | reasoning | 19th c. | 525,639 | 486,792 | f5f2166a95509f4ae6fdf81ccb7334489c8efa0eec5340d476d43ef83cacb49d | unique |

## Not prepared in this pass (reference data, not training prose)

| File | What it is | Raw bytes |
|---|---|---:|
| pg29765.txt | Webster's Revised Unabridged Dictionary 1913 — Knowledge Atoms source | 28,956,350 |
| mpron.txt | Moby Pronunciator — reference word list | 5,493,251 |
| mobypos.txt | Moby Part-of-Speech — reference word list | 3,237,558 |
| mhyph.txt | Moby Hyphenator — reference word list (Latin-1 divider byte) | 2,602,250 |
| eng_sentences_CC0.tsv.bz2 | Tatoeba English CC0 sentences — compressed TSV; simple-prose candidate, needs decompression + sentence extraction | 1,288,887 |

## Notes and anomalies

- No empty or near-empty outputs. Smallest prepared file is pg1.txt (Declaration of
  Independence, 10,694 bytes) — the low raw→prepared ratio for pg1/pg5 is Gutenberg
  boilerplate around a short document, not data loss.
- pg17684 (Moore's Life of Byron, Vol. 1) interleaves biography with Byron's letters;
  classified letters, flagged for filtering if a pure-letters battery is built.
- pg5018's Gutenberg header attributes editorship oddly ("John Tyler"); the file is the
  collected State of the Union addresses, 1789 onward. Era labels for multi-volume sets
  use the original work's century; translations note the translation century.
- All 104 outputs are clean English prose per the tool's byte statistics (unique-byte
  counts 61–94, consistent with ordinary text); no OCR-garbage or non-English files found.
- Era labels for medicine/law/science are the works' original centuries — historical
  knowledge (notably the 20th-c. home-medicine volumes), not modern authority.
