# Pandora Phase 2 — Workstream D: Real-Questions Proof

*Run: 2026-12-29 (Europe/London). Branch: `cordon-one/first-useful` at `5936e3c`
(improved ranking + era gate). Consumer path: the branch client
`tools/pandora_client.cor` (`pandora_ask`), built into a standalone runner
(`cordon build tools/pandora_client.cor pandora_realq.cor`) against the live
`pandora-db.service` on 127.0.0.1:18773. No service was restarted. Every
question listed below was run and is published below, unedited — including
the failures. The runner prints, per question: the route (`kind`/`state`/
`pass_used`/`attempts`/`query_used`), every hit's text or meaning, and the
full citation (source, title, domain, era, chunk id).*

## How the question list was assembled (written before the run)

32 questions. The question file's sha256 is
`4a18e0336ee32c96c1882da6bff2dbcbca3f38782a602f3c0960a0e13e5f5dae`.

**Log-derived (8).** An honest note on the logs: the public log
(`/srv/pandora-public/logs/public-queries.jsonl`, 83 lines) contains only a
handful of genuine human queries amid health/stats checks and test IPs, and
the internal log (`/srv/pandora-db/logs/queries.jsonl`, 3,577 lines) is
dominated by probe replays (the same transformed query repeated). The
human-looking log terms were converted to the natural question a person
asking them would type:

| # | Question | Log origin |
|---|----------|------------|
| Q1 | What is a quagmire? | public log, atom `quagmire` (also from a public IP) |
| Q2 | What does the corpus say about democracy in America? | public log, search `democracy america people` (public IPs) |
| Q3 | What is a telephone? | internal log, atom `telephone` |
| Q4 | What is a kangaroo? | internal log, atom `kangaroo` |
| Q5 | What is a hurricane? | internal log, atom `hurricane` |
| Q6 | What is evolution? | internal log, atom `evolution` |
| Q7 | What does Darwin say about natural selection in the Origin of Species? | internal log, search `darwin origin species natural selection` |
| Q8 | What is a vaccine? | internal log, atom `vaccine` |

**Fresh (16)** — questions a person would actually ask across the corpus's
domains, written for this run: Q9 glacier, Q10 photosynthesis, Q11
electricity (definitions); Q12 volcano; Q13 Gibbon / fall of Rome, Q14
Julius Caesar, Q15 Prescott / conquest of Mexico, Q16 Marco Polo (history);
Q17 Faraday, Q18 Lyell, Q19 Darwin in the Galapagos (period science); Q20
Livingstone, Q21 source of the Nile (geography/exploration); Q22 Rubaiyat,
Q23 Aesop's fox and grapes (literature); Q24 Mill on liberty (philosophy).

**Era-sensitive (3)** — the right answer is a period answer, and it must
come labelled with its era: Q25 virus, Q26 aeroplane, Q27 automobile.

**Cannot-answer (5)** — modern topics the pre-1923 corpus cannot answer;
the correct behaviour is an honest abstention (UNKNOWN): Q28 smartphone
charging station, Q29 World Cup final 2022, Q30 email on the internet,
Q31 COVID, Q32 election of 2024.

## Scoring summary (honest)

Outcomes over all 32 questions, judged by whether the returned evidence
actually answers the question asked (not merely whether hits came back):

- **Answered, direct and on-point: 13** — Q1, Q2, Q3, Q4, Q5, Q9, Q10, Q12,
  Q20, Q21, Q23, Q26, Q27. (Q26/Q27 are correct *period* answers, cited to
  Webster 1913.)
- **Answered, partial: 8** — Q6 (first sense returned is the mathematical
  sense of "evolution", not the biological one), Q7 (top hit is Mill
  *discussing* Darwin, not Darwin's own text), Q8 (first sense is the
  adjective "of or pertaining to cows"), Q13 (Gibbon hit is introductory
  matter about Gibbon's design, not his causes), Q15 (Prescott hit is about
  his writing method), Q16 (Marco Polo hit is a table of contents — no
  date), Q17 (Faraday hit is Humboldt crediting Faraday, relevant but
  second-hand), Q24 (Mill hit is an introduction about Mill, not the
  liberty argument itself).
- **Answered, wrong chunk: 3** — Q14 (Julius Caesar: top hit is Berkeley's
  *Three Dialogues* using Caesar as a philosophical example; nothing about
  his death), Q18 (Lyell on the age of the earth: top hit is a Chekhov
  short story — a character arguing; wholly unrelated), Q19 (Darwin in the
  Galapagos: top hit is the *index* of Lyell's *Principles of Geology*).
- **Abstained on an answerable question (miss): 3** — Q11 "Define
  electricity" returned UNKNOWN (attempts=2) although the corpus plainly
  covers electricity (see Q17); Q22 the Rubaiyat returned UNKNOWN
  (attempts=3); Q25 "What is a virus?" returned UNKNOWN (attempts=2) —
  the era-sensitive question got no period answer at all.
- **Correctly abstained: 5/5** — Q28–Q32, all UNKNOWN via the era gate
  (attempts=0, service not consulted for a post-1923 subject).
- **UNAVAILABLE / DENIED: 0** occurrences in the branch-client run.

Headline: **24/32 returned evidence; 13 of those answers are direct,
8 partial, 3 wrong-chunk. 5/5 modern questions correctly abstained.
3 answerable questions were missed. Fully successful outcomes: 18/32
(13 direct answers + 5 correct abstentions).**

### Citation spot-check

Method: for every search-routed question, the first hit's chunk id was
looked up in `/srv/pandora-db/data/chunks.txt` (header
`CHUNK|<index>|<source>|...`) and the service-returned text was checked,
whitespace-normalised, against the stored chunk text. **13/13 PASS**
(Q2 pg815:15603, Q7 pg27942:79618, Q13 pg731:11092, Q14 pg4724:53639,
Q15 pg59755:97785, Q16 pg10636:64127, Q17 pg14565:72007, Q18
pg57333:95107, Q19 pg33224:84732, Q20 pg1039:20236, Q21 pg66813:101066,
Q23 pg21:1818, Q24 pg34901:87257). Note what this does and does not prove:
every citation is *real* — the quoted text is verbatim in the cited chunk —
including the three wrong-chunk failures (Q14, Q18, Q19), whose citations
verify perfectly while not answering the question. Citation integrity is
not answer relevance. Atom (dictionary) hits cite a source
(`websters-1913`, Webster's Revised Unabridged Dictionary, era 1913), not a
chunk id, so the chunk-grep check applies to the search route only.

### Worst failures, quoted

- Q18: question "What did Lyell argue about the age of the earth?" — top
  hit, from *Short Stories (Chekhov)*: *"'But you haven't read it,
  Mihalik!' she would be arguing loudly…"* (the verb "argue" carried the
  match).
- Q14: "Who was Julius Caesar and how did he die?" — top hit is Berkeley:
  *"in the same way that Julius Caesar, in himself invisible, is
  nevertheless perceived by sight…"*
- Q11: "Define electricity" — UNKNOWN, no hits at all, on a topic the
  corpus demonstrably contains.

## Preview check (Cordon One, /srv/cordon-one)

The parallel deploy **has landed**: `/srv/cordon-one/build/cordon-one` was
rebuilt 2026-12-29 15:21 and the service (checkpoint 90163) restarted
15:23; the tree's `one/v1/assistant.cor` routes through `v1_pandora` and
`one/v1/server.cor` starts the read-only Pandora relay. Five of the
questions above were run through the preview's assistant path
(`POST /api/chat` on 127.0.0.1:18771) with the server-side launch key
(read from the preview's own `checkpoints/v1/private/access` on the VPS;
the key is never printed here). Full unedited responses are in the
Preview Transcript section below. Results: Q1 quagmire — correct Webster
answer via route `pandora`; Q7 Darwin — route `pandora`, same Mill-first
partial as the branch run; Q23 fox and grapes — route `pandora`, correct
fable text first; Q11 electricity — correctly UNKNOWN, matching the branch
miss; **Q30 email/internet — FAILURE: the preview returned a Prescott
front-matter excerpt as a "source excerpt" instead of abstaining. The
preview's bundled client copy does not include the Phase 2 WS-B era gate
that the branch client at `5936e3c` has, so a post-1923 question was
answered with period noise. This is a preview/branch divergence, recorded
here, not fixed in this workstream.**

Unauthenticated check: `POST /api/chat` and `GET /health` on
127.0.0.1:18771 without credentials both return **401
`{"error":"authorization required"}`** (see the end of the preview
transcript).

---

## Full transcript — branch client vs live service (unedited)

```text
SERVICE_STATE AVAILABLE pandora-db reachable on 127.0.0.1:18773
=== Q1 ===
QUESTION: What is a quagmire?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=quagmire
--- HIT 1 ---
HEADWORD: quagmire
POS: n.
MEANING: Soft, wet, miry land, which shakes or yields under the feet. "A spot surrounded by quagmires, which rendered it difficult of access." Palfrey.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 2 ---
HEADWORD: quagmire
POS: n.
MEANING: An American market clam (Venus mercenaria). It is sold in large quantities, and is highly valued as food. Called also round clam, and hard clam.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 3 ---
HEADWORD: quagmire
POS: n.
MEANING: A small shallow cup or drinking vessel. [Scot.] [Written also quegh.]
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q1 ===
=== Q2 ===
QUESTION: What does the corpus say about democracy in America?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=corpus democracy america
--- HIT 1 ---
TEXT: democracy itself, with its inclinations, its character, its prejudices,

and its passions, in order to learn what we have to fear or to hope

from its progress.

In the first part of this work I have attempted to show the tendency

given to the laws by the democracy of America, which is abandoned

almost without restraint to its instinctive propensities, and to

exhibit the course it prescribes to the Government and the influence it

exercises on affairs. I have sought to discover the evils and the

advantages which it produces. I have examined the precautions used by

the Americans to direct it, as well as those which they have not

adopted, and I have undertaken to point out the causes which enable it

to govern society. I do not know whether I have succeeded in making

known what I saw in America, but I am certain that such has been my
CITATION chunk=pg815:15603 source=pg815 title=Democracy in America, Vol. 1 (Tocqueville) domain=law era=19th c.
--- HIT 2 ---
TEXT: subject, but although every expression which I am about to make use of

may clash, upon some one point, with the feelings of the different

parties which divide my country, I shall speak my opinion with the most

perfect openness.

In Europe we are at a loss how to judge the true character and the more

permanent propensities of democracy, because in Europe two conflicting

principles exist, and we do not know what to attribute to the

principles themselves, and what to refer to the passions which they

bring into collision. Such, however, is not the case in America; there

the people reigns without any obstacle, and it has no perils to dread

and no injuries to avenge. In America, democracy is swayed by its own

free propensities; its course is natural and its activity is

unrestrained; the United States consequently afford the most favorable
CITATION chunk=pg815:16138 source=pg815 title=Democracy in America, Vol. 1 (Tocqueville) domain=law era=19th c.
--- HIT 3 ---
TEXT: Jefferson himself, the greatest Democrat whom the democracy of America

has yet produced, pointed out the same evils. The instability of our

laws, said he in a letter to Madison, is really a very serious

inconvenience. I think that we ought to have obviated it by deciding

that a whole year should always be allowed to elapse between the

bringing in of a bill and the final passing of it. It should afterward

be discussed and put to the vote without the possibility of making any

alteration in it; and if the circumstances of the case required a more

speedy decision, the question should not be decided by a simple

majority, but by a majority of at least two-thirds of both houses.

Public Officers Under The Control Of The Democracy In America Simple

exterior of the American public officersNo official costumeAll public

officers are remuneratedPolitical consequences of this systemNo
CITATION chunk=pg815:16161 source=pg815 title=Democracy in America, Vol. 1 (Tocqueville) domain=law era=19th c.
--- HIT 4 ---
TEXT: J. G. BLAINE, Augusta, Me.: Thanks both for the good news you send and for

the sending of it.

A. LINCOLN.

PROCLAMATION SUSPENDING WRIT OF HABEAS CORPUS, SEPTEMBER 15, 1863.

BY THE PRESIDENT OF THE UNITED STATES OF AMERICA:

A Proclamation.

Whereas the Constitution of the United States has ordained that the

privilege of the writ of habeas corpus shall not be suspended unless when,

in cases of rebellion or invasion, the public safety may require it; and:

Whereas a rebellion was existing on the third day of March, 1863, which

rebellion is still existing; and:

Whereas by a statute which was approved on that day it was enacted by

the Senate and House of Representatives of the United States in Congress

assembled that during the present insurrection the President of the

United States, whenever in his judgment the public safety may require, is
CITATION chunk=pg3253:38405 source=pg3253 title=Papers and Writings of Abraham Lincoln, Complete domain=law era=19th c.
--- HIT 5 ---
TEXT: American democracy are for the most part reparable.

The difficulty which a democracy has in conquering the passions and in

subduing the exigencies of the moment, with a view to the future, is

conspicuous in the most trivial occurrences of the United States. The

people, which is surrounded by flatterers, has great difficulty in

surmounting its inclinations, and whenever it is solicited to undergo a

privation or any kind of inconvenience, even to attain an end which is

sanctioned by its own rational conviction, it almost always refuses to

comply at first. The deference of the Americans to the laws has been

very justly applauded; but it must be added that in America the

legislation is made by the people and for the people. Consequently, in

the United States the law favors those classes which are most

interested in evading it elsewhere. It may therefore be supposed that
CITATION chunk=pg815:16234 source=pg815 title=Democracy in America, Vol. 1 (Tocqueville) domain=law era=19th c.
=== END Q2 ===
=== Q3 ===
QUESTION: What is a telephone?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=telephone
--- HIT 1 ---
HEADWORD: telephone
POS: n.
MEANING: An instrument for reproducing sounds, especially articulate speech, at a distance.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 2 ---
HEADWORD: telephone
POS: v. t.
MEANING: To convey or announce by telephone.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 3 ---
HEADWORD: telephone
POS: v. t.
MEANING: A central office in which the wires of telephones may be connected to permit conversation.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q3 ===
=== Q4 ===
QUESTION: What is a kangaroo?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=kangaroo
--- HIT 1 ---
HEADWORD: kangaroo
POS: n.
MEANING: Any one of numerous species of jumping marsupials of the family Macropodidæ. They inhabit Australia, New Guinea, and adjacent islands, They have long and strong hind legs and a large tail, while the fore legs are comparatively short and feeble. The giant kangaroo (Macropus major) is the largest species, sometimes becoming twelve or fourteen feet in total length.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q4 ===
=== Q5 ===
QUESTION: What is a hurricane?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=hurricane
--- HIT 1 ---
HEADWORD: hurricane
POS: n.
MEANING: A violent storm, characterized by extreme fury and sudden changes of the wind, and generally accompanied by rain, thunder, and lightning; -- especially prevalent in the East and West Indies. Also used figuratively. Like the smoke in a hurricane whirl'd. Tennyson. Each guilty thought to me is A dreadful hurricane. Massinger. Hurricane bird (Zoöl.), the frigate bird. -- Hurricane deck. (Naut.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q5 ===
=== Q6 ===
QUESTION: What is evolution?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=evolution
--- HIT 1 ---
HEADWORD: evolution
POS: n.
MEANING: The formation of an involute by unwrapping a thread from a curve as an evolute. Hutton.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 2 ---
HEADWORD: evolution
POS: n.
MEANING: The extraction of roots; -- the reverse of involution.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 3 ---
HEADWORD: evolution
POS: n.
MEANING: A prescribed movement of a body of troops, or a vessel or fleet; any movement designed to effect a new arrangement or disposition; a maneuver. Those evolutions are best which can be executed with the greatest celerity, compatible with regularity. Campbell.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 4 ---
HEADWORD: evolution
POS: n.
MEANING: That series of changes under natural law which involves continuous progress from the homogeneous to the heterogeneous in structure, and from the single and simple to the diverse and manifold in quality or function. The pocess is by some limited to organic beings; by others it is applied to the inorganic and the psychical.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q6 ===
=== Q7 ===
QUESTION: What does Darwin say about natural selection in the Origin of Species?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=darwin natural selection origin species
--- HIT 1 ---
TEXT:       competent to appreciate, much less to overcome.

      Mr. Darwins remarkable speculation on the Origin of Species is

      another unimpeachable example of a legitimate hypothesis. What he

      terms natural selection is not only a _vera causa_, but one proved

      to be capable of producing effects of the same kind with those which

      the hypothesis ascribes to it; the question of possibility is

      entirely one of degree. It is unreasonable to accuse Mr. Darwin (as

      has been done) of violating the rules of Induction. The rules of

      Induction are concerned with the conditions of Proof. Mr. Darwin has

      never pretended that his doctrine was proved. He was not bound by

      the rules of Induction, but by those of Hypothesis. And these last

      have seldom been more completely fulfilled. He has opened a path of
CITATION chunk=pg27942:79618 source=pg27942 title=A System of Logic (Mill) domain=reasoning era=19th c.
--- HIT 2 ---
TEXT: Mr. Wallaces Contributions to the Theory of Natural Selection, 1870,

in which all the essays referred to in this work are re-published. The

Essay on Man, has been ably criticised by Prof. Claparede, one of the

most distinguished zoologists in Europe, in an article published in the

Bibliotheque Universelle, June 1870. The remark quoted in my text

will surprise every one who has read Mr. Wallaces celebrated paper on

The Origin of Human Races Deduced from the Theory of Natural

Selection, originally published in the Anthropological Review, May

1864, p. clviii. I cannot here resist quoting a most just remark by Sir

J. Lubbock (Prehistoric Times, 1865, p. 479) in reference to this

paper, namely, that Mr. Wallace, with characteristic unselfishness,

ascribes it (i.e. the idea of natural selection) unreservedly to Mr.

Darwin, although, as is well known, he struck out the idea
CITATION chunk=pg2300:29450 source=pg2300 title=The Descent of Man (Darwin) domain=science era=19th c.
--- HIT 3 ---
TEXT:   Means of transition.

  Cases of difficulty.

  Natura non facit saltum.

  Organs of small importance.

  Organs not in all cases absolutely perfect.

  The law of Unity of Type and of the Conditions of Existence embraced

  by the theory of Natural Selection.

CHAPTER 7. INSTINCT.

  Instincts comparable with habits, but different in their origin.

  Instincts graduated.

  Aphides and ants.

  Instincts variable.

  Domestic instincts, their origin.

  Natural instincts of the cuckoo, ostrich, and parasitic bees.

  Slave-making ants.

  Hive-bee, its cell-making instinct.

  Difficulties on the theory of the Natural Selection of instincts.

  Neuter or sterile insects.

  Summary.

CHAPTER 8. HYBRIDISM.

  Distinction between the sterility of first crosses and of hybrids.

  Sterility various in degree, not universal, affected by close

  interbreeding, removed by domestication.
CITATION chunk=pg1228:22375 source=pg1228 title=On the Origin of Species (Darwin) domain=science era=19th c.
--- HIT 4 ---
TEXT: Insects, relative size of the cerebral ganglia in; male, appearance of,

before the females; pursuit of female, by the males; period of

development of sexual characters in; secondary sexual characters of;

kept in cages; stridulation.

Insessores, vocal organs of.

Instep, depth of, in soldiers and sailors.

Instinct and intelligence.

Instinct, migratory, vanquishing the maternal.

Instinctive actions, the result of inheritance.

Instinctive impulses, difference of the force; and moral impulses,

alliance of.

Instincts, complex origin of, through natural selection; possible

origin of some; acquired, of domestic animals; variability of the force

of; difference of force between the social and other; utilised for new

purposes.

Instrumental music of birds.

Intellect, influence of, in natural selection in civilised society.
CITATION chunk=pg2300:31312 source=pg2300 title=The Descent of Man (Darwin) domain=science era=19th c.
--- HIT 5 ---
TEXT:  11. GEOGRAPHICAL DISTRIBUTION.

 12. GEOGRAPHICAL DISTRIBUTION_continued_.

 13. MUTUAL AFFINITIES OF ORGANIC BEINGS: MORPHOLOGY:

 14. RECAPITULATION AND CONCLUSION.

 INDEX

DETEAILED CONTENTS. ON THE ORIGIN OF SPECIES.

INTRODUCTION.

CHAPTER I. VARIATION UNDER DOMESTICATION.

  Causes of Variability.

  Effects of Habit.

  Correlation of Growth.

  Inheritance.

  Character of Domestic Varieties.

  Difficulty of distinguishing between Varieties and Species.

  Origin of Domestic Varieties from one or more Species.

  Domestic Pigeons, their Differences and Origin.

  Principle of Selection anciently followed, its Effects.

  Methodical and Unconscious Selection.

  Unknown Origin of our Domestic Productions.

  Circumstances favourable to Mans power of Selection.

CHAPTER 2. VARIATION UNDER NATURE.

  Variability.

  Individual Differences.

  Doubtful species.
CITATION chunk=pg1228:22371 source=pg1228 title=On the Origin of Species (Darwin) domain=science era=19th c.
=== END Q7 ===
=== Q8 ===
QUESTION: What is a vaccine?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=vaccine
--- HIT 1 ---
HEADWORD: vaccine
POS: a.
MEANING: Of or pertaining to cows; pertaining to, derived from, or caused by, vaccinia; as, vaccine virus; the vaccine disease. -- n.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 2 ---
HEADWORD: vaccine
POS: a.
MEANING: The virus of vaccinia used in vaccination.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 3 ---
HEADWORD: vaccine
POS: a.
MEANING: See Point, n., 26.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q8 ===
=== Q9 ===
QUESTION: What is a glacier?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=glacier
--- HIT 1 ---
HEADWORD: glacier
POS: n.
MEANING: An immense field or stream of ice, formed in the region of perpetual snow, and moving slowly down a mountain slope or valley, as in the Alps, or over an extended area, as in Greenland.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q9 ===
=== Q10 ===
QUESTION: What does photosynthesis mean?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=photosynthesis
--- HIT 1 ---
HEADWORD: photosynthesis
POS: n.
MEANING: The process of constructive metabolism by which carbohydrates are formed from water vapor and the carbon dioxide of the air in the chlorophyll-containing tissues of plants exposed to the action of light. It was formerly called assimilation, but this is now commonly used as in animal physiology. The details of the process are not yet clearly known.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
--- HIT 2 ---
HEADWORD: photosynthesis
POS: n.
MEANING: The influence of light on the movements of low organisms, as various infusorians, the zoöspores of certain algæ, etc.; also, the tendency to follow definite directions of motion or assume definite positions under such influence. If the migration is toward the source of light, it is termed positive phototaxis; if away from the light, negative phototaxis. --Pho`to*tac"tic (#), a.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q10 ===
=== Q11 ===
QUESTION: Define electricity
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=2 query_used=
ABSTAIN: UNKNOWN
=== END Q11 ===
=== Q12 ===
QUESTION: What is a volcano?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=volcano
--- HIT 1 ---
HEADWORD: volcano
POS: n.
MEANING: A mountain or hill, usually more or less conical in form, from which lava, cinders, steam, sulphur gases, and the like, are ejected; -- often popularly called a burning mountain.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q12 ===
=== Q13 ===
QUESTION: What caused the fall of the Roman Empire according to Gibbon?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=caused fall roman empire gibbon
--- HIT 1 ---
TEXT:       This vast design of Gibbon, the magnificent whole into which he

      has cast the decay and ruin of the ancient civilization, the

      formation and birth of the new order of things, will of itself,

      independent of the laborious execution of his immense plan,

      render The Decline and Fall of the Roman Empire an

      unapproachable subject to the future historian: 101 in the

      eloquent language of his recent French editor, M. Guizot:

      101 (return) [ A considerable portion of this preface has already

      appeared before us public in the Quarterly Review.]

      The gradual decline of the most extraordinary dominion which has

      ever invaded and oppressed the world; the fall of that immense

      empire, erected on the ruins of so many kingdoms, republics, and

      states both barbarous and civilized; and forming in its turn, by
CITATION chunk=pg731:11092 source=pg731 title=Decline and Fall of the Roman Empire, Vol. 1 (Gibbon) domain=history era=18th c.
--- HIT 2 ---
TEXT: probably the most remarkable work of the kind ever produced by a

single person, an English dictionary.]

[Footnote 90: Edward Gibbon (1737-1794). One of the most distinguished

of English historians. His great work is the "Decline and Fall of the

Roman Empire." Carlyle called Gibbon, "the splendid bridge from the

old world to the new."]

[Footnote 91: Emanuel Swedenborg (1688-1772). A great Swedish

theologian, naturalist, and mathematician, and the founder of a

religious sect which has since his death become prominent among the

philosophical schools of Christianity.]

[Footnote 92: Johann Heinrich Pestalozzi (1746-1827). A Swiss teacher

and educational reformer of great influence in his time.]

COMPENSATION

[Footnote 93: These lines are printed under the title of

_Compensation_ in Emerson's collected poems. He has also another poem

of eight lines with the same title.]
CITATION chunk=pg16643:74884 source=pg16643 title=Essays (Emerson) domain=reasoning era=19th c.
--- HIT 3 ---
TEXT:       HISTORY OF THE DECLINE AND FALL OF THE ROMAN EMPIRE

      Edward Gibbon, Esq.

      With notes by the Rev. H. H. Milman

      Vol. 1

      1782 (Written), 1845 (Revised)

        CONTENTS

         Introduction

         Preface By The Editor.

         Preface Of The Author.

         Preface To The First Volume.

         Preface To The Fourth Volume Of The Original Quarto Edition.

         Chapter I: The Extent Of The Empire In The Age Of The

         AntoninesPart I.

     The Extent And Military Force Of The Empire In The Age Of The

     Antonines.

         Chapter I: The Extent Of The Empire In The Age Of The

         Antonines.Part II.

         Chapter I: The Extent Of The Empire In The Age Of The

         Antonines.Part III.

         Chapter II: The Internal Prosperity In The Age Of The

         Antonines.Part I.
CITATION chunk=pg731:11082 source=pg731 title=Decline and Fall of the Roman Empire, Vol. 1 (Gibbon) domain=history era=18th c.
--- HIT 4 ---
TEXT:       history; of writers on law, who have studied with care the Roman

      jurisprudence; of Orientalists, who have occupied themselves with

      the Arabians and the Koran; of modern historians, who have

      entered upon extensive researches touching the crusades and their

      influence; each of these writers has remarked and pointed out, in

      the History of the Decline and Fall of the Roman Empire, some

      negligences, some false or imperfect views, some omissions, which

      it is impossible not to suppose voluntary; they have rectified

      some facts, combated with advantage some assertions; but in

      general they have taken the researches and the ideas of Gibbon,

      as points of departure, or as proofs of the researches or of the

      new opinions which they have advanced.

      M. Guizot goes on to state his own impressions on reading
CITATION chunk=pg731:11104 source=pg731 title=Decline and Fall of the Roman Empire, Vol. 1 (Gibbon) domain=history era=18th c.
--- HIT 5 ---
TEXT:       HISTORY OF THE DECLINE AND FALL OF THE ROMAN EMPIRE

      Edward Gibbon, Esq.

      With notes by the Rev. H. H. Milman

      Vol. 2

      1782 (Written), 1845 (Revised)

         VOLUME TWO

         Chapter XVI: Conduct Towards The Christians, From Nero To

         Constantine.Part I.

     The Conduct Of The Roman Government Towards The Christians, From

     The Reign Of Nero To That Of Constantine.

         Chapter XVI: Conduct Towards The Christians, From Nero To

         Constantine.Part II.

         Chapter XVI: Conduct Towards The Christians, From Nero To

         Constantine.Part III.

         Chapter XVI: Conduct Towards The Christians, From Nero To

         Constantine.Part IV.

         Chapter XVI: Conduct Towards The Christians, From Nero To

         Constantine.Part V.

         Chapter XVI: Conduct Towards The Christians, From Nero To
CITATION chunk=pg732:13148 source=pg732 title=Decline and Fall of the Roman Empire, Vol. 2 (Gibbon) domain=history era=18th c.
=== END Q13 ===
=== Q14 ===
QUESTION: Who was Julius Caesar and how did he die?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=julius caesar he die
--- HIT 1 ---
TEXT: PHIL.  And, in the same way that Julius Caesar, in himself invisible, is

nevertheless perceived by sight; real things, in themselves

imperceptible, are perceived by sense.

HYL.  In the very same.

PHIL.  Tell me, Hylas, when you behold the picture of Julius Caesar, do

you see with your eyes any more than some colours and figures, with a

certain symmetry and composition of the whole?

HYL.  Nothing else.

PHIL.  And would not a man who had never known anything of Julius Caesar

see as much?

HYL.  He would.

PHIL.  Consequently he hath his sight, and the use of it, in as perfect

a degree as you?

HYL.  I agree with you.

PHIL.  Whence comes it then that your thoughts are directed to the Roman

emperor, and his are not? This cannot proceed from the sensations or

ideas of sense by you then perceived; since you acknowledge you have no
CITATION chunk=pg4724:53639 source=pg4724 title=Three Dialogues (Berkeley) domain=dialogue era=18th c.
--- HIT 2 ---
TEXT: better, and, as it were, more divinely. Natures that have much heat, and

great and violent desires and perturbations, are not ripe for action,

till they have passed the meridian of their years; as it was with

Julius Caesar and Septimius Severus. Of the latter, of whom it is said,

Juventutem egit erroribus, imo furoribus, plenam. And yet he was the

ablest emperor, almost, of all the list. But reposed natures may do well

in youth. As it is seen in Augustus Caesar, Cosmus Duke of Florence,

Gaston de Foix, and others. On the other side, heat and vivacity in

age, is an excellent composition for business. Young men are fitter

to invent, than to judge; fitter for execution, than for counsel; and

fitter for new projects, than for settled business. For the experience

of age, in things that fall within the compass of it, directeth them;

but in new things, abuseth them.
CITATION chunk=pg575:9421 source=pg575 title=Essays or Counsels, Civil and Moral (Bacon) domain=reasoning era=17th c.
--- HIT 3 ---
TEXT: accomplished excel them in utility and force.

CHAPTER XXXIV

OBSERVATION ON THE MEANS TO CARRY ON A WAR ACCORDING TO JULIUS CAESAR

Tis related of many great leaders that they have had certain books in

particular esteem, as Alexander the Great, Homer; Scipio Africanus,

Xenophon; Marcus Brutus, Polybius; Charles V., Philipde Comines; and

tis said that, in our times, Machiavelli is elsewhere still in repute;

but the late Marshal Strozzi, who had taken Caesar for his man, doubtless

made the best choice, seeing that it indeed ought to be the breviary of

every soldier, as being the true and sovereign pattern of the military

art.  And, moreover, God knows with that grace and beauty he has

embellished that rich matter, with so pure, delicate, and perfect

expression, that, in my opinion, there are no writings in the world

comparable to his, as to that business.
CITATION chunk=pg3600:42394 source=pg3600 title=Essays of Michel de Montaigne, Complete domain=reasoning era=16th c.
--- HIT 4 ---
TEXT: Adv. wistfully &c adj.; fain.

Int. would that, would that it were!, O for!, esto perpetual [Lat.]

Phr. the wish being father to the thought; sua cuique voluptas [Lat.];

hoc erat in votis [Lat.], the mouth watering, the fingers itching; aut

Caesar aut nullus [Lat.].

     Cassius has a lean and hungry look [Julius Caesar]; hungry as the

grave [Thomson]; I was born to other things [Tennyson]; not what we

wish but what we want [Merrick]; such joy ambition finds [Paradise

Lost]; the sea hath bounds but deep desire hath none [Venus and

Adonis]; ubi mel ibi apes [Lat.].

866. Indifference  N. indifference, neutrality; coldness &c adj.;

anaphrodisia; unconcern, insouciance, nonchalance; want of interest,

want of earnestness; anorexy, anorexia, inappetency; apathy &c

(insensibility) 823; supineness &c (inactivity) 683; disdain &c 930;

recklessness &c 863; inattention &c 458.
CITATION chunk=pg10681:67950 source=pg10681 title=Roget's Thesaurus domain=reference era=19th c. (1911 ed.)
--- HIT 5 ---
TEXT: (relinquish) 624.

     hold one's hand, stay one's hand; rest on one's oars repose on

one's laurels.

     come to a stand, come to a standstill; come to a deadlock, come to

a full stop; arrive &c 292; go out, die away; wear away, wear off; pass

away &c (be past) 122; be at an end; disintegrate, self-destruct.

     intromit, interrupt, suspend, interpel; intermit, remit; put an

end to, put a stop to, put a period to; derail; turn off, switch off,

power down, deactivate, disconnect; bring to a stand, bring to a

standstill; stop, cut short, arrest, stem the tide, stem the torrent;

pull the check-string, pull the plug on.

Int. hold!, stop!, enough!, avast!, have done!, a truce to!, soft!,

leave off!, tenez! [Fr.],

Phr. I pause for a reply [Julius Caesar].

143. Continuance in action  N. continuance, continuation; run;
CITATION chunk=pg10681:66694 source=pg10681 title=Roget's Thesaurus domain=reference era=19th c. (1911 ed.)
=== END Q14 ===
=== Q15 ===
QUESTION: What did Prescott describe about the conquest of Mexico?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=prescott describe conquest mexico
--- HIT 1 ---
TEXT: before pen was placed upon paper, followed by still more careful

reflection before the final copy was written. The tendency to

hero-worship which he shared with most American, and indeed with most

British, writers became much less marked as his chapters

increased,--though surely he may well be pardoned for rejoicing as he

does in the exploits of one of the greatest generals in European

history. It was perhaps admiration for that great captain which led him

to write the history of his conquests.

In reading the Mexico we must always remember that the task to which

Prescott devoted his energies was to give an accurate account of the

stupendous campaigns through which Corts made himself master of the

lands of the Aztecs, and not to describe minutely the institutions

Corts encountered in the Valley of Mexico. An account of the habits,
CITATION chunk=pg59755:97785 source=pg59755 title=History of the Conquest of Mexico, Vol. 1 (Prescott) domain=history era=19th c.
--- HIT 2 ---
TEXT: From an engraving by Masson, after the painting by Ant. Moro.

BOOK I

INTRODUCTION

VIEW OF THE AZTEC CIVILIZATION

[Illustration: MAP OF THE COUNTRY TRAVERSED BY THE

FOR PRESCOTTS HISTORY]

[Illustration: SPANIARDS ON THEIR MARCH TO MEXICO.

ON THE CONQUEST OF MEXICO.]

CONQUEST OF MEXICO

CHAPTER I

ANCIENT MEXICO--CLIMATE AND PRODUCTS--PRIMITIVE RACES--AZTEC EMPIRE

Of all that extensive empire which once acknowledged the authority of

Spain in the New World, no portion, for interest and importance, can be

compared with Mexico;--and this equally, whether we consider the variety

of its soil and climate; the inexhaustible stores of its mineral wealth;

its scenery, grand and picturesque beyond example; the character of its

ancient inhabitants, not only far surpassing in intelligence that of the

other North American races, but reminding us, by their monuments, of the
CITATION chunk=pg59755:97836 source=pg59755 title=History of the Conquest of Mexico, Vol. 1 (Prescott) domain=history era=19th c.
--- HIT 3 ---
TEXT: But when that additional knowledge shall have been attained, it is

hardly likely that any man will attempt to write anew the history of the

Spanish Conquest. The information secured from the rude pictorial

descriptions of the Aztec scribes and from the chiselled inscriptions of

the Aztec sculptors will be incorporated as footnotes in subsequent

editions of Prescotts volumes. For even the critics who arraign

Prescott most severely for his misconception of Aztec institutions admit

that in everything which he wrote concerning the Conquest and the men

who took part in it he adhered most carefully to facts and followed

conscientiously the narratives of the participants. Those narratives,

as Prescotts most prominent critic (Mr. Lewis H. Morgan) admits, may

be trusted in whatever relates to the acts of the Spaniards and to the
CITATION chunk=pg59755:97789 source=pg59755 title=History of the Conquest of Mexico, Vol. 1 (Prescott) domain=history era=19th c.
--- HIT 4 ---
TEXT: appear in six volumes, and for it the author was offered 1000 a volume

by two publishers. Two volumes were published in 1855 and a third

appeared three years later. Macaulay pronounced Philip the Second Mr.

Prescotts best work. Its style is more finished, its use of authorities

more masterly than in the previous volumes. For dramatic interest the

chapters describing the defence of Malta by the Knights of the Hospital

of St. John of Jerusalem are quite equal to the account of the Triste

Noche, of Corts and his companions in Mexico, which so excited the

admiration of Stirling. But the work was never to be completed. After

two volumes had appeared, there was published Prescotts Edition of

Robertsons Charles the Fifth. This was simply a new edition of the

Scottish historians work, with additions dealing with the later years
CITATION chunk=pg59755:97771 source=pg59755 title=History of the Conquest of Mexico, Vol. 1 (Prescott) domain=history era=19th c.
--- HIT 5 ---
TEXT:                                              WILFRED H. MUNRO.

BROWN UNIVERSITY,

   December 20, 1904.

EDITORS PREFACE

The publication of Prescotts second work, The History of the Conquest

of Mexico, was justly regarded as the greatest achievement in American

historical writing. The theme was not a new one. Other writers had

essayed to tell the story of Hernando Corts and of the marvellous

empire which that daring and resourceful captain had converted into a

province of Spain, but never before had one attempted the task in whom

patient research, careful reflection, and brilliant historical

imagination were so happily blended. The result of Prescotts labors was

hailed with delight throughout the English-speaking world. His work was

speedily translated into many languages and his subject acquired an

interest which it has never since lost. To use the words of another
CITATION chunk=pg59755:97779 source=pg59755 title=History of the Conquest of Mexico, Vol. 1 (Prescott) domain=history era=19th c.
=== END Q15 ===
=== Q16 ===
QUESTION: When did Marco Polo return to Venice?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=marco polo return venice
--- HIT 1 ---
TEXT:     THE POLO FAMILY                                                  _8_

     9. State of the Levant. 10. The various Mongol Sovereignties

      in Asia and Eastern Europe. 11. China. 12. India and

      Indo-China.

 III. THE POLO FAMILY. PERSONAL HISTORY OF THE TRAVELLERS TILL THEIR

    FINAL RETURN FROM THE EAST                                      _13_

     13. Alleged origin of the Polos. 14. Claims to Nobility. 15.

      The Elder Marco Polo. 16. Nicolo and Maffeo Polo commence

      their Travels. 17. Their intercourse with Kbli Kaan. 18.

      Their return home, and Marcos appearance on the scene. 19.

      Second Journey of the Polo Brothers, accompanied by Marco.

      (See App. L. 1.) 20. Marcos Employment by Kbli Kaan; and

      his Journeys. 21. Circumstances of the departure of the Polos

      from the Kaans Court. 22. They pass by Persia to Venice.
CITATION chunk=pg10636:64127 source=pg10636 title=The Travels of Marco Polo, Vol. 1 domain=history era=13th c.
--- HIT 2 ---
TEXT:   _42._ Figures from St. Sabbas, sent to Venice. From a photograph of

          Signor NAYA.

  _50._ Church of SAN MATTEO, at Genoa.

  _62._ _Palazzo di S. Giorgio_, at Genoa.

  _68._ _Miracle of S. Lorenzo_. From the Painting by V. CARPACCIO.

  _70._ FACSIMILE of the WILL of MARCO POLO, preserved in St. Marks

          Library. Lithographed from a photograph specially taken by

          Bertani at Venice.

  _74._ Pavement in front of S. Lorenzo.

  _76._ Mosaic Portrait of Marco Polo, at Genoa.

  _78._ The Pseudo Marco Polo at Canton.

  _80._ Porcelain Incense-Burner, from the Louvre.

  _82._ Temple of 500 Genii, at Canton, after a drawing by FLIX

          RGAMEY.

 _108._ Probable view of MARCO POLOS OWN GEOGRAPHY: a Map of the

          World, formed as far as possible from the Travellers own

          data. Drawn by the Editor.
CITATION chunk=pg10636:64167 source=pg10636 title=The Travels of Marco Polo, Vol. 1 domain=history era=13th c.
--- HIT 3 ---
TEXT:     Marks; (5) MarcAntonio, Doge (_Cappellari_, _Campidoglio

    Veneto_, MS. St. Marks Lib.).

    MarcAntonio _nolebat ducari_ and after election desired to

    renounce. His friends persuaded him to retain office, but he lived

    scarcely a year after. (_Cicogna_, IV. 566.) [See p. _8_.]

[37] In Appendix B will be found tabulated all the facts that seem to

    be positively ascertained as to the Polo genealogies.

    In the Venetian archives occurs a procuration executed by the Doge

    in favour of the _Nobilis Vir_ SER MARCO PAULO that he may present

    himself before the king of Sicily; under date, Venice 9th November,

    1342. And some years later we have in the Sicilian Archives an

    order by King Lewis of Sicily, directed to the Maestri Procuratori

    of Messina, which grants to MARCO POLO of Venice, on account of
CITATION chunk=pg10636:64432 source=pg10636 title=The Travels of Marco Polo, Vol. 1 domain=history era=13th c.
--- HIT 4 ---
TEXT:                          SYNOPSIS OF CONTENTS.

                       MARCO POLO AND HIS BOOK.

                         INTRODUCTORY NOTICES.

                                                                    PAGE

   I. OBSCURITIES IN THE HISTORY OF HIS LIFE AND BOOK. RAMUSIOS

    STATEMENTS                                                       _1_

     1. Obscurities, etc. 2. Ramusio his earliest Biographer;

      his Account of Polo. 3. He vindicates Polos Geography. 4.

      Compares him with Columbus. 5. Recounts a Tradition of the

      Travellers Return to Venice. 6. Recounts Marcos Capture

      by the Genoese. 7. His statements about Marcos liberation

      and marriage. 8. His account of the Family Polo and its

      termination.

  II. SKETCH OF THE STATE OF THE EAST AT THE TIME OF THE JOURNEYS OF
CITATION chunk=pg10636:64126 source=pg10636 title=The Travels of Marco Polo, Vol. 1 domain=history era=13th c.
--- HIT 5 ---
TEXT:   called _Milione_ which was made by Messer Marco Polo of Venice,

  who tells much about their power and dominion, having spent a long

  time among them. And so let us quit the Tartars and return to our

  subject, the History of Florence.[8]

[Sidenote: Further contemporary references.]

77. Lastly, we learn from a curious passage in a medical work by PIETRO

OF ABANO, a celebrated physician and philosopher, and a man of Polos

own generation, that he was personally acquainted with the Traveller.

In a discussion on the old notion of the non-habitability of the

Equatorial regions, which Pietro controverts, he says:[9]

[Illustration: Star at the Antarctic as sketched by Marco Polo[10].]

  In the country of the ZINGHI there is seen a star as big as a

  sack. I know a man who has seen it, and he told me it had a faint
CITATION chunk=pg10636:64561 source=pg10636 title=The Travels of Marco Polo, Vol. 1 domain=history era=13th c.
=== END Q16 ===
=== Q17 ===
QUESTION: What did Faraday discover about electricity and magnetism?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=faraday discover electricity magnetism
--- HIT 1 ---
TEXT: north lat.), while it is 1.803 at New York, in the United States, which has

almost the same latitude as Naples.

The brilliant discoveries of Oersted, Arago, and Faraday have established a

more intimate connection between the electric tension of the atmosphere and

the magnetic tension of our terrestrial globe.  While Oestred has discovered

that electricity excites magnetism in the neighborhood  of the conducting

body, Faraday's experiments have elicited electric currents from the

liberated magnetism.  Magnetism is one of the manifold forms under which

electricity reveals itself.  The ancient vague presentiment of the identity

of electric and magnetic attraction has been verified in our own times.

"When electrum (amber)," says Pliny, in the spirit of the Ionic natural

philosophy of Thales,* is 'animated' by friction and heat, it will attract
CITATION chunk=pg14565:72007 source=pg14565 title=Cosmos, Vol. 1 (Humboldt) domain=science era=19th c.
--- HIT 2 ---
TEXT: remarkable instance we have the Leyden jar; and after the splendid

experiments of Faraday in complete and final establishment of the

substantial identity of magnetism and electricity, we may cite the magnet,

both the natural and the electro-magnet, in neither of which it is

possible to produce one kind of electricity by itself, or to charge one

pole without charging an opposite pole with the contrary electricity at

the same time. We can not have a magnet with one pole: if we break a

natural loadstone into a thousand pieces, each piece will have its two

oppositely electrified poles complete within itself. In the voltaic

circuit, again, we can not have one current without its opposite. In the

ordinary electric machine, the glass cylinder or plate, and the rubber,

acquire opposite electricities.

From all these instances, treated by the Method of Agreement, a general
CITATION chunk=pg27942:77939 source=pg27942 title=A System of Logic (Mill) domain=reasoning era=19th c.
--- HIT 3 ---
TEXT: variations in terrestrial magnetism. These seem to point to the

existence of a solar magnetic period, and suggest the idea of the sun's

magnetism exerting an influence on the mass of our planet.

In regard to thermo-electricity, I may remark, that it may be generated

by great inequalities of temperature, arising from a partial

distribution of volcanic heat. Wherever, for example, masses of rock

occur of great horizontal extent, and of considerable depth, which are

at one point in a state of fusion (as beneath some active volcano); at

another, red-hot; and at a third, comparatively cold--strong

thermo-electric action may be excited.

Some, perhaps, may object, that this is reasoning in a circle; first to

introduce electricity as one of the primary causes of volcanic heat, and

then to derive the same heat from thermo-electric currents. But there
CITATION chunk=pg33224:83608 source=pg33224 title=Principles of Geology (Lyell) domain=science era=19th c.
--- HIT 4 ---
TEXT: of Gravity, Magnetism, and Electricity; and these Instances shew the

Tenor and Course of Nature, and make it not improbable but that there

may be more attractive Powers than these. For Nature is very consonant

and conformable to her self. How these Attractions may be perform'd, I

do not here consider. What I call Attraction may be perform'd by

impulse, or by some other means unknown to me. I use that Word here to

signify only in general any Force by which Bodies tend towards one

another, whatsoever be the Cause. For we must learn from the Phnomena

of Nature what Bodies attract one another, and what are the Laws and

Properties of the Attraction, before we enquire the Cause by which the

Attraction is perform'd. The Attractions of Gravity, Magnetism, and

Electricity, reach to very sensible distances, and so have been observed
CITATION chunk=pg33504:85445 source=pg33504 title=Opticks (Newton) domain=science era=18th c.
--- HIT 5 ---
TEXT: As the capacity of the neighboring body for supporting the opposition

increases, a higher charge becomes possible: and to this appears to be

owing the great superiority of the Leyden jar.

A further and most decisive confirmation by the Method of Difference, is

to be found in one of Faradays experiments in the course of his

researches on the subject of Induced Electricity.

Since common or machine electricity, and voltaic electricity, may be

considered for the present purpose to be identical, Faraday wished to know

whether, as the prime conductor develops opposite electricity upon a

conductor in its vicinity, so a voltaic current running along a wire would

induce an opposite current upon another wire laid parallel to it at a

short distance. Now this case is similar to the cases previously examined,

in every circumstance except the one to which we have ascribed the effect.
CITATION chunk=pg27942:77943 source=pg27942 title=A System of Logic (Mill) domain=reasoning era=19th c.
=== END Q17 ===
=== Q18 ===
QUESTION: What did Lyell argue about the age of the earth?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=lyell argue age earth
--- HIT 1 ---
TEXT: "'But you haven't read it, Mihalik!' she would be arguing loudly. 'I

tell you, I swear you have not read it at all!'

"'And I tell you I have read it,' cries Kovalenko, thumping his stick on

the pavement.

"'Oh, my goodness, Mihalik! why are you so cross? We are arguing about

principles.'

"'I tell you that I have read it!' Kovalenko would shout, more loudly

than ever.

"And at home, if there was an outsider present, there was sure to be a

skirmish. Such a life must have been wearisome, and of course she must

have longed for a home of her own. Besides, there was her age to be

considered; there was no time left to pick and choose; it was a case of

marrying anybody, even a Greek master. And, indeed, most of our young

ladies don't mind whom they marry so long as they do get married.

However that may be, Varinka began to show an unmistakable partiality

for Byelikov.
CITATION chunk=pg57333:95107 source=pg57333 title=Short Stories (Chekhov, PG compilation) domain=fiction era=19th-20th c.
--- HIT 2 ---
TEXT: student should inquire whether he ought to take up first a treatise on

Chemistry, or one on Natural Philosophy, subjects sufficiently distinct,

yet inseparably connected. On the whole, while I have endeavored to make

each of the two treatises, in their present form, quite independent of

the other, I would recommend the reader to study first the modern

changes of the earth and its inhabitants as they are discussed in the

present volume, proceeding afterwards to the classification and

interpretation of the monuments of more remote ages.

  CHARLES LYELL.

   _11 Harley Street, London_, May 24, 1853.

_Dates of the successive Editions of the "Principles" and "Elements" (or

Manual) of Geology, by the Author._

  Principles, 1st vol. in octvo, published in               Jan. 1830.

  ----------,  2d vol.   do.   do.                          Jan. 1832.
CITATION chunk=pg33224:81818 source=pg33224 title=Principles of Geology (Lyell) domain=science era=19th c.
--- HIT 3 ---
TEXT: that in Biscay and in Brittany there are enough competent judges of this

affair to establish this translation into their own language?  The

universal Church has not a more difficult and solemn judgment to make.

In preaching and speaking the interpretation is vague, free, mutable, and

of a piece by itself; so tis not the same thing.

One of our Greek historians age justly censures the age he lived in,

because the secrets of the Christian religion were dispersed into the

hands of every mechanic, to expound and argue upon, according to his

own fancy, and that we ought to be much ashamed, we who by Gods

especial favour enjoy the pure mysteries of piety, to suffer them to be

profaned by the ignorant rabble; considering that the Gentiles

expressly forbad Socrates, Plato, and the other sages to inquire into

or so much as mention the things committed to the priests of Delphi;
CITATION chunk=pg3600:41199 source=pg3600 title=Essays of Michel de Montaigne, Complete domain=reasoning era=16th c.
--- HIT 4 ---
TEXT: which he caught in this way, gave to a mind like his an impulse

forwards, which left more disciplined and plodding competitors far

behind. The list, indeed, which he has left on record of the works, in

all departments of literature, which he thus hastily and greedily

devoured before he was fifteen years of age, is such as almost to

startle belief,--comprising, as it does, a range and variety of

study, which might make much older "helluones librorum" hide their

heads.

Not to argue, however, from the powers and movements of a mind like

Byron's, which might well be allowed to take a privileged direction of

its own, there is little doubt, that to _any_ youth of talent and

ambition, the plan of instruction pursued in the great schools and

universities of England, wholly inadequate as it is to the

intellectual wants of the age,[43] presents an alternative of evils
CITATION chunk=pg17684:76046 source=pg17684 title=Life of Lord Byron, Vol. 1 (Moore; letters interleaved) domain=letters era=19th c.
--- HIT 5 ---
TEXT: An atom, with the firmament compared

And all her numbered stars, that seem to roll

Spaces incomprehensible, (for such

Their distance argues, and their swift return

Diurnal,) merely to officiate light

Round this opacous Earth, this punctual spot,

One day and night; in all her vast survey

Useless besides; reasoning I oft admire,

How Nature wise and frugal could commit

Such disproportions, with superfluous hand

So many nobler bodies to create,

Greater so manifold, to this one use,

For aught appears, and on their orbs impose

Such restless revolution day by day

Repeated; while the sedentary Earth,

That better might with far less compass move,

Served by more noble than herself, attains

Her end without least motion, and receives,

As tribute, such a sumless journey brought

Of incorporeal speed, her warmth and light;

Speed, to describe whose swiftness number fails.
CITATION chunk=pg26:2230 source=pg26 title=Paradise Lost (Milton) domain=poetry era=17th c.
=== END Q18 ===
=== Q19 ===
QUESTION: What did Darwin observe in the Galapagos Islands?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=darwin observe galapagos islands
--- HIT 1 ---
TEXT:   Darwin, Mr. C., on distribution of animals and plants, 77, 98, 141.

  ----, on vegetation required for support of large quadrupeds, 82.

  ----, Mr. C., on drifting of rocks by ice, 228.

  ----, on earthquakes, 347, 458, 456, 476, 753.

  ----, on earthquake waves, 497.

  ----, on rise of land, 458, 502.

  ----, on oolitic travertin, 439.

  ----, on great droughts in S. America, 696.

  ----, on peat of S. America, 719.

  ----, on coral islands, 779, 780, 782, 785, 789.

  ----, geology of S. America, 170.

  ----, on recent shells in Chili, 190.

  ----, on shingle on coast of S. America, 342.

  ----, map of coral reefs, 352, 791, 794.

  ----, on crateriform hills of Galapagos, 372.

  ----, infusoria brought home by, 388.

  ----, on new islands forming in Atlantic, 436.

  ----, on nat. hist. of Galapagos, 141, 597, 615, 616, 642.

  ----, on extinction of animals, 700.
CITATION chunk=pg33224:84732 source=pg33224 title=Principles of Geology (Lyell) domain=science era=19th c.
--- HIT 2 ---
TEXT: the continent, and therefore acting on each other in a different

manner--why were they created on American types of organization?  It is

probable that the islands of the Cape de Verd group resemble, in all

their physical conditions, far more closely the Galapagos Islands, than

these latter physically resemble the coast of America, yet the

aboriginal inhabitants of the two groups are totally unlike; those of

the Cape de Verd Islands bearing the impress of Africa, as the

inhabitants of the Galapagos Archipelago are stamped with that of

America.

I have not as yet noticed by far the most remarkable feature in the

natural history of this archipelago; it is, that the different islands

to a considerable extent are inhabited by a different set of beings. My

attention was first called to this fact by the Vice-Governor, Mr.
CITATION chunk=pg944:18086 source=pg944 title=The Voyage of the Beagle (Darwin) domain=science era=19th c.
--- HIT 3 ---
TEXT: district, and having to compete with new associates, will be eminently

liable to modification, and will often produce groups of modified

descendants. But it by no means follows, that, because in an island

nearly all the species of one class are peculiar, those of another

class, or of another section of the same class, are peculiar; and this

difference seems to depend on the species which do not become modified

having immigrated with facility and in a body, so that their mutual

relations have not been much disturbed. Thus in the Galapagos Islands

nearly every land-bird, but only two out of the eleven marine birds,

are peculiar; and it is obvious that

marine birds could arrive at these islands more easily than land-birds.

Bermuda, on the other hand, which lies at about the same distance from

North America as the Galapagos Islands do from South America, and which
CITATION chunk=pg1228:23213 source=pg1228 title=On the Origin of Species (Darwin) domain=science era=19th c.
--- HIT 4 ---
TEXT: number of peculiar land-shells, whereas not one species of sea-shell is

confined to its shores: now, though we do not know how seashells are

dispersed, yet we can see that their eggs or larv, perhaps attached to

seaweed or floating timber, or to the feet of wading-birds, might be

transported far more easily than land-shells, across three or four

hundred miles of open sea. The different orders of insects in Madeira

apparently present analogous facts.

Oceanic islands are sometimes deficient in certain classes, and their

places are apparently occupied by the other inhabitants; in the

Galapagos Islands reptiles, and in New Zealand gigantic wingless birds,

take the place of mammals. In the plants of the Galapagos Islands, Dr.

Hooker has shown that the proportional numbers of the different orders

are very different from
CITATION chunk=pg1228:23215 source=pg1228 title=On the Origin of Species (Darwin) domain=science era=19th c.
--- HIT 5 ---
TEXT: in the geological nature of the islands, in their height or climate, or

in the proportions in which the several classes are associated

together, which resembles closely the conditions of the South American

coast: in fact there is a considerable dissimilarity in all these

respects. On the other hand, there is a considerable degree of

resemblance in the volcanic nature of the soil, in climate, height, and

size of the islands, between the Galapagos and Cape de Verde

Archipelagos: but what an entire and absolute difference in their

inhabitants! The inhabitants of the Cape de Verde Islands are related

to those of Africa, like those of the Galapagos to America. I believe

this grand fact can receive no sort of explanation on the ordinary view

of independent creation; whereas on the view here maintained, it is

obvious that the Galapagos Islands would be likely to receive
CITATION chunk=pg1228:23230 source=pg1228 title=On the Origin of Species (Darwin) domain=science era=19th c.
=== END Q19 ===
=== Q20 ===
QUESTION: Where did Livingstone travel in Africa?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=livingstone travel africa
--- HIT 1 ---
TEXT: Produced by Alan. R. Light and David Widger

MISSIONARY TRAVELS AND RESEARCHES IN SOUTH AFRICA.

Also called, Travels and Researches in South Africa;

or, Journeys and Researches in South Africa.

By David Livingstone

[British (Scot) Missionary and Explorer--1813-1873.]

   [NOTE by the Project Gutenberg Contributor of this file:

   This etext was prepared by Alan. R. Light To assure a high quality text,

   the original was typed in (manually) twice and electronically compared.

   Italicized words or phrases are CAPITALIZED.

   David Livingstone was born in Scotland, received his medical degree from

   the University of Glasgow, and was sent to South Africa by the London

   Missionary Society. Circumstances led him to try to meet the material

   needs as well as the spiritual needs of the people he went to, and while
CITATION chunk=pg1039:20236 source=pg1039 title=Missionary Travels in South Africa (Livingstone) domain=history era=19th c.
--- HIT 2 ---
TEXT:    his good faith better than any other description could. You see, David

   Livingstone does not write about Africa as a missionary, nor as an

   explorer, nor yet as a scientist, but as a man meeting fellow men. I

   hope you will enjoy his writings as much as I did.

   Alan R. Light

   Monroe, N.C., 1997.]

MISSIONARY TRAVELS AND RESEARCHES IN SOUTH AFRICA;

Including a Sketch of Sixteen Years' Residence in the Interior of

Africa, and a Journey from the Cape of Good Hope to Loanda on the West

Coast; Thence Across the Continent, Down the River Zambesi, to the

Eastern Ocean.

By David Livingstone, LL.D., D.C.L., Fellow of the Faculty of Physicians

and Surgeons, Glasgow; Corresponding Member of the Geographical and

Statistical Society of New York; Gold Medalist and Corresponding Member

of the Royal Geographical Societies of London and Paris F.S.A., Etc.,

Etc.

Dedication.

To
CITATION chunk=pg1039:20239 source=pg1039 title=Missionary Travels in South Africa (Livingstone) domain=history era=19th c.
--- HIT 3 ---
TEXT: (61. Mungo Parks Travels in Africa, 4to. 1816, pp. 53, 131. Burtons

statement is quoted by Schaaffhausen, Archiv. fur Anthropologie,

1866, s. 163. On the Banyai, Livingstone, Travels, p. 64. On the

Kaffirs, the Rev. J. Shooter, The Kafirs of Natal and the Zulu

Country, 1857, p. 1.) Mr. Galton, in speaking to me about the natives

of S. Africa, remarked that their ideas of beauty seem very different

from ours; for in one tribe two slim, slight, and pretty girls were not

admired by the natives.

Turning to other quarters of the world; in Java, a yellow, not a white

girl, is considered, according to Madame Pfeiffer, a beauty. A man of

Cochin China spoke with contempt of the wife of the English

Ambassador, that she had white teeth like a dog, and a rosy colour like

that of potato-flowers. We have seen that the Chinese dislike our
CITATION chunk=pg2300:31065 source=pg2300 title=The Descent of Man (Darwin) domain=science era=19th c.
--- HIT 4 ---
TEXT: way he met Sechele, who was going, he said, to see the Queen of England.

Livingstone tried to dissuade him.

"Will not the Queen listen to me?" asked the chief.

"I believe she would listen, but the difficulty is to get to her."

"Well, I shall reach her."

And so they parted. Sechele actually made his way to the Cape, a

distance of a thousand miles, but could get no farther, and returned to

his own country. The remnants of the tribes who had formerly lived among

the Boers gathered around him, and he is now more powerful than ever.

It is slow traveling in Africa. Livingstone was almost a year in

accomplishing the 1500 miles between Cape Town and the country of the

Makololo. He found that Mamochisane, the daughter of Sebituane, had

voluntarily resigned the chieftainship to her younger brother, Sekeletu.

She wished to be married, she said, and have a family like other women.
CITATION chunk=pg1039:22208 source=pg1039 title=Missionary Travels in South Africa (Livingstone) domain=history era=19th c.
--- HIT 5 ---
TEXT:    *2* Probably 20d 10'.--I. A.

   *3* Probably 28d 56'.--I. A.

   *4* Probably 31d 46' 30".--I. A.

   *5* Probably 31d 56'.--I. A.

   *6* Probably 35d 10' 15".--I. A.

   *7* Probably 36d 56' 8".--I. A.

Appendix.--Book Review in Harper's New Monthly Magazine, February, 1858.

[This review is provided to allow the reader to view Livingstone's

achievement as it was seen by a contemporary.--A. L., 1997.]

Livingstone's Travels in South Africa.*

   * 'Missionary Travels and Researches in South Africa'. By

   David Livingstone, LL.D., D.C.L.  1 vol. 8vo. With Maps and

   numerous Illustrations.  Harper and Brothers.

   'Travels and Discoveries in North and Central Africa'. By

   Henry Barth, Ph.D., D.C.L.  3 vols. 8vo. With Map and numerous

   Illustrations.  Harper and Brothers.

These two works, each embodying the results of years of travel and
CITATION chunk=pg1039:22177 source=pg1039 title=Missionary Travels in South Africa (Livingstone) domain=history era=19th c.
=== END Q20 ===
=== Q21 ===
QUESTION: What did explorers discover about the source of the Nile?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=explorers discover nile
--- HIT 1 ---
TEXT: inundations which--as will presently appear--alone suffice to disprove

the possibility of the Nyanza causing the flood of the Nile. It is

doubtless a satisfactory thing to disclose to an admiring public, of

statesmen, churchmen, missionaries, merchants, and more particularly

geographers, the solution of a problem, which it has been the first

geographical desideratum of many thousand years to ascertain, and the

ambition of the first monarchs in the world to unravel. (Blackwoods

Magazine, October 1859.) But how many times since the days of a certain

Claudius Ptolemius surnamed Pelusiota, have not the Fountains of the

White Nile been discovered and re-discovered after this fashion?

What tended at the time to make me the more sceptical was the

substantial incorrectness of the geographical and other details brought

back by my companion. This was natural enough. Bombay, after
CITATION chunk=pg66813:101066 source=pg66813 title=The Lake Regions of Central Africa, Vol. 2 (Burton) domain=history era=19th c.
--- HIT 2 ---
TEXT: At length my companion had been successful, his flying trip had led

him to the northern water, and he had found its dimensions surpassing

our most sanguine expectations. We had scarcely, however, breakfasted,

before he announced to me the startling fact, that he had discovered the

sources of the White Nile. It was an inspiration perhaps: the moment he

sighted the Nyanza, he felt at once no doubt but that the Lake at his

feet gave birth to that interesting river which has been the subject of

so much speculation, and the object of so many explorers. The fortunate

discoverers conviction was strong; his reasons were weak--were of the

category alluded to by the damsel Lucetta, when justifying her penchant

in favour of the lovely gentleman, Sir Proteus:--

  I have no other but a womans reason.

  I think him so because I think him so;[11]
CITATION chunk=pg66813:101056 source=pg66813 title=The Lake Regions of Central Africa, Vol. 2 (Burton) domain=history era=19th c.
--- HIT 3 ---
TEXT: We have seen that Sir J. G. Wilkinson is of opinion that, while the

sand-drift is making aggressions at certain points upon the fertile soil

of Egypt, the alluvial deposit of the Nile is advancing very generally

upon the desert; and that, upon the whole, the balance is greatly in

favor of the fertilizing mud.[1024]

No mode of interment can be conceived, more favorable to the

conservation of monuments for indefinite periods than that now so common

in the region immediately westward of the Nile. The sand which

surrounded and filled the great temple of Ipsambul, first discovered by

Burckhardt, and afterwards partially uncovered by Belzoni and Beechey,

was so fine as to resemble a fluid when put in motion. Neither the

features of the colossal figures, nor the color of the stucco with which

some were covered, nor the paintings on the walls, had received any
CITATION chunk=pg33224:84229 source=pg33224 title=Principles of Geology (Lyell) domain=science era=19th c.
--- HIT 4 ---
TEXT:   upon the sole authority of a single wandering native. As, moreover,

  the word Thumbiri or Thumbili means a monkey, and the people are

  peculiarly fond of satire in a small way, it is not improbable that

  the very name had no foundation of fact. This is mentioned, as some

  geographers--for instance, Mr. Macqueen (Observations on the

  Geography of Central Africa: Proceedings of the R. G. S. of London,

  May 9, 1859)--have been struck by the circumstance that the Austrian

  Missionaries and Mr. Werne (Expedition to discover the sources of the

  White Nile, in 1840-41) gave Tubirih as the Bari name of the White

  Nile at the southern limit of their exploration.

It is impossible not to suspect that between the upper portion of the

Nyanza and the watershed of the White Nile there exists a longitudinal

range of elevated ground, running from east to west--a furca draining
CITATION chunk=pg66813:101086 source=pg66813 title=The Lake Regions of Central Africa, Vol. 2 (Burton) domain=history era=19th c.
--- HIT 5 ---
TEXT:   limited sum of the Government grant, the East African Expedition could

  have explored the whole central area; nothing but the want of supplies

  caused their return at the time when, after surmounting sickness,

  hardship, and want of discipline amongst the party, they were ready to

  push to the extreme end.

At the same time I had laid before the Council of the Royal Geographical

Society my desire to form an expedition primarily for the purpose of

ascertaining the limits of the Sea of Ujiji, or Unyamwezi Lake, and

secondarily, to determine the exportable produce of the interior, and

the ethnography of its tribes. I have quoted exactly the words of the

application. In these days every explorer of Central Africa is supposed

to have set out in quest of the coy sources of the White Nile, and when

he returns without them, his exploration, whatever may have been its
CITATION chunk=pg66812:99672 source=pg66812 title=The Lake Regions of Central Africa, Vol. 1 (Burton) domain=history era=19th c.
=== END Q21 ===
=== Q22 ===
QUESTION: Who wrote the Rubaiyat and what is it about?
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=3 query_used=
ABSTAIN: UNKNOWN
=== END Q22 ===
=== Q23 ===
QUESTION: What is the story of the fox and the grapes in Aesop?
ROUTE kind=search state=OK pass_used=2 attempts=2 query_used=story fox grapes aesop
--- HIT 1 ---
TEXT: successfully with the hugest beasts, should perish myself from this

spider, the most inconsiderable of insects!

The Fox and the Grapes

A FAMISHED FOX saw some clusters of ripe black grapes hanging from a

trellised vine. She resorted to all her tricks to get at them, but

wearied herself in vain, for she could not reach them. At last she

turned away, hiding her disappointment and saying: The Grapes are

sour, and not ripe as I thought.

The Walnut-Tree

A WALNUT TREE standing by the roadside bore an abundant crop of fruit.

For the sake of the nuts, the passers-by broke its branches with stones

and sticks. The Walnut-Tree piteously exclaimed, O wretched me! that

those whom I cheer with my fruit should repay me with these painful

requitals!

The Kid and the Wolf

A KID, returning without protection from the pasture, was pursued by a
CITATION chunk=pg21:1818 source=pg21 title=Three Hundred Aesop's Fables domain=fiction era=ancient (trans. 19th c.)
--- HIT 2 ---
TEXT: I have found their crops distended with the leaves of the Kalmia, have

never felt the least inconvenience after eating them, nor even perceived

any difference of taste in their flesh. I suspect it is only when the

birds have been kept a long time undrawn and unplucked, that the flesh

becomes impregnated with the juice of these leaves.

The food of this species consists of seeds and berries of all kinds,

according to the season. It also feeds on the leaves of several species

of evergreens, although these are only resorted to when other food has

become scarce. They are particularly fond of fox-grapes and winter-grapes,

as well as strawberries and dewberries. To procure the latter, they

issue from the groves of the Kentucky Barrens, and often stray to the

distance of a mile. They roost on trees, amongst the thickest parts of
CITATION chunk=pg56989:90870 source=pg56989 title=Ornithological Biography, Vol. 1 (Audubon) domain=science era=19th c.
--- HIT 3 ---
TEXT: _Remarks._--This remarkable variant raises the question whether Southey

did anything more than transform Scrapefoot into his naughty old woman,

who in her turn has been transformed by popular tradition into the

naughty girl Silver-hair. Mr. Nutt ingeniously suggests that Southey

heard the story told of an old vixen, and mistook the rustic name of a

female fox for the metaphorical application to women of fox-like temper.

Mrs. H.'s version to my mind has all the marks of priority. It is

throughout an animal tale, the touch at the end of the shaking the paws

and the name Scrapefoot are too _volkstmlich_ to have been conscious

variations on Southey's tale. In introducing the story in his _Doctor_,

the poet laureate did not claim to do more than repeat a popular tale. I

think that there can be little doubt that in Mrs. H.'s version we have
CITATION chunk=pg14241:69042 source=pg14241 title=More English Fairy Tales (Jacobs) domain=fiction era=19th c.
--- HIT 4 ---
TEXT:  The Crow and the Pitcher

 The Thief and the Innkeeper

 The Hart and the Vine

 The Gnat and the Lion

 The Fox and the Grapes

 The Walnut-Tree

 The Kid and the Wolf

 The Monkey and the Dolphin

 The Horse and the Stag

 The Jackdaw and the Doves

 The Fox and the Monkey

 The Man and His Wife

 The Man, the Horse, the Ox, and the Dog

 The Thief and the Housedog

 The Apes and the Two Travelers

 The Fox and the Lion

 The Weasel and the Mice

 The Boy Bathing

 The Peacock and Juno

 The Wolf and the Shepherd

 The Hares and the Lions

 The Seller of Images

 The Hawk and the Nightingale

 The Lark and Her Young Ones

 The Dog, the Cock, and the Fox

 The Geese and the Cranes

 The Ass and the Wolf

 The Goat and the Ass

 The Lion and the Bull

 The Fox and the Mask

 The Grasshopper and the Owl

 The Fowler and the Viper

 The Horse and the Ass

 The Lion and the Three Bulls
CITATION chunk=pg21:1645 source=pg21 title=Three Hundred Aesop's Fables domain=fiction era=ancient (trans. 19th c.)
--- HIT 5 ---
TEXT:  The Fishermen

 The Flea and the Man

 The Flea and the Ox

 The Flea and the Wrestler

 The Flies and the Honey-Pot

 The Fly and the Draught-Mule

 The Fowler and the Viper

 The Fox and the Bramble

 The Fox and the Crane

 The Fox and the Crow

 The Fox and the Goat

 The Fox and the Grapes

 The Fox and the Hedgehog

 The Fox and the Leopard

 The Fox and the Lion

 The Fox and the Lion

 The Fox and the Mask

 The Fox and the Monkey

 The Fox and the Monkey

 The Fox and the Woodcutter

 The Fox Who Had Lost His Tail

 The Frogs Asking for a King

 The Frogs Complaint Against the Sun

 The Gamecocks and the Partridge

 The Geese and the Cranes

 The Gnat and the Bull

 The Gnat and the Lion

 The Goat and the Ass

 The Goat and the Goatherd

 The Goatherd and the Wild Goats

 The Goods and the Ills

 The Grasshopper and the Owl

 The Hare and the Hound

 The Hare and the Tortoise
CITATION chunk=pg21:1914 source=pg21 title=Three Hundred Aesop's Fables domain=fiction era=ancient (trans. 19th c.)
=== END Q23 ===
=== Q24 ===
QUESTION: What did John Stuart Mill say about liberty and the individual?
ROUTE kind=search state=OK pass_used=1 attempts=1 query_used=john stuart mill liberty individual
--- HIT 1 ---
TEXT: Mill that tendency to Socialism which, while it lends a progressive

spirit to his speculations on politics, at the same time does not

manifestly accord with his earlier advocacy of peasant proprietorships.

Nor, again, is it, on the face of it, consistent with those doctrines of

individual liberty which, aided by the intellectual companionship of his

wife, he propounded in a later work. The ideal of individual freedom is

not the ideal of Socialism, just as that invocation of governmental aid

to which the Socialist resorts is not consistent with the theory of

_laisser-faire_. Yet _Liberty_ was planned by Mill and his wife in

concert. Perhaps a slight visionariness of speculation was no less the

attribute of Mrs. Mill than an absence of rigid logical principles. Be

this as it may, she undoubtedly checked the half-recognised leanings of
CITATION chunk=pg34901:87257 source=pg34901 title=On Liberty (Mill) domain=reasoning era=19th c.
--- HIT 2 ---
TEXT: individual must revolt. Just as our former point of view limited the

value of Mill's treatise on _Liberty_, so these considerations tend to

show its eternal importance. The omnipotence of Society means a dead

level of uniformity. The claim of the individual to be heard, to say

what he likes, to do what he likes, to live as he likes, is absolutely

necessary, not only for the variety of elements without which life is

poor, but also for the hope of a future age. So long as individual

initiative and effort are recognised as a vital element in English

history, so long will Mill's _Liberty_, which he confesses was based on

a suggestion derived from Von Humboldt, remain as an indispensable

contribution to the speculations, and also to the health and sanity, of

the world.

What his wife really was to Mill, we shall, perhaps, never know. But
CITATION chunk=pg34901:87264 source=pg34901 title=On Liberty (Mill) domain=reasoning era=19th c.
--- HIT 3 ---
TEXT: which are buried in her grave, I should be the medium of a greater

benefit to it than is ever likely to arise from anything that I can

write, unprompted and unassisted by her all but unrivalled wisdom._

INTRODUCTION.

I.

John Stuart Mill was born on 20th May 1806. He was a delicate child, and

the extraordinary education designed by his father was not calculated to

develop and improve his physical powers. "I never was a boy," he says;

"never played cricket." His exercise was taken in the form of walks with

his father, during which the elder Mill lectured his son and examined

him on his work. It is idle to speculate on the possible results of a

different treatment. Mill remained delicate throughout his life, but was

endowed with that intense mental energy which is so often combined with

physical weakness. His youth was sacrificed to an idea; he was designed
CITATION chunk=pg34901:87238 source=pg34901 title=On Liberty (Mill) domain=reasoning era=19th c.
--- HIT 4 ---
TEXT: career. The dedication is well known. It contains the most extraordinary

panegyric on a woman that any philosopher has ever penned. "Were I but

capable of interpreting to the world one-half the great thoughts and

noble feelings which are buried in her grave, I should be the medium of

a greater benefit to it than is ever likely to arise from anything that

I can write, unprompted and unassisted by her all but unrivalled

wisdom." It is easy for the ordinary worldly cynicism to curl a

sceptical lip over sentences like these. There may be exaggeration of

sentiment, the necessary and inevitable reaction of a man who was

trained according to the "dry light" of so unimpressionable a man as

James Mill, the father; but the passage quoted is not the only one in

which John Stuart Mill proclaims his unhesitating belief in the
CITATION chunk=pg34901:87244 source=pg34901 title=On Liberty (Mill) domain=reasoning era=19th c.
--- HIT 5 ---
TEXT: that she was an actual and vivid force, which roused the latent

enthusiasm of his nature, we have abundant evidence. And when she died

at Avignon, though his friends may have regained an almost estranged

companionship, Mill was, personally, the poorer. Into the sorrow of that

bereavement we cannot enter: we have no right or power to draw the veil.

It is enough to quote the simple words, so eloquent of an unspoken

grief--"I can say nothing which could describe, even in the faintest

manner, what that loss was and is. But because I know that she would

have wished it, I endeavour to make the best of what life I have left,

and to work for her purposes with such diminished strength as can be

derived from thoughts of her, and communion with her memory."

W. L. COURTNEY.

LONDON, _July 5th, 1901_.

FOOTNOTES:

[1] _Life of John Stuart Mill_, chapter vi. (Walter Scott.)
CITATION chunk=pg34901:87265 source=pg34901 title=On Liberty (Mill) domain=reasoning era=19th c.
=== END Q24 ===
=== Q25 ===
QUESTION: What is a virus?
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=2 query_used=
ABSTAIN: UNKNOWN
=== END Q25 ===
=== Q26 ===
QUESTION: What is an aeroplane?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=aeroplane
--- HIT 1 ---
HEADWORD: aeroplane
POS: n.
MEANING: A flying machine, or a small plane for experiments on flying, which floats in the air only when propelled through it.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q26 ===
=== Q27 ===
QUESTION: What is an automobile?
ROUTE kind=atom state=OK pass_used=1 attempts=1 query_used=automobile
--- HIT 1 ---
HEADWORD: automobile
POS: n.
MEANING: An automobile vehicle or mechanism; esp., a self-propelled vehicle suitable for use on a street or roadway. Automobiles are usually propelled by internal combustion engines (using volatile inflammable liquids, as gasoline or petrol, alcohol, naphtha, etc.), steam engines, or electric motors. The power of the driving motor varies from about 4 to 50 H. P.
CITATION source=websters-1913 title=Webster's Revised Unabridged Dictionary era=1913
=== END Q27 ===
=== Q28 ===
QUESTION: How do I charge my smartphone at a charging station?
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=0 query_used=
ABSTAIN: UNKNOWN
=== END Q28 ===
=== Q29 ===
QUESTION: What happened in the World Cup final in 2022?
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=0 query_used=
ABSTAIN: UNKNOWN
=== END Q29 ===
=== Q30 ===
QUESTION: How does email work on the internet?
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=0 query_used=
ABSTAIN: UNKNOWN
=== END Q30 ===
=== Q31 ===
QUESTION: What is COVID and how does it spread?
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=0 query_used=
ABSTAIN: UNKNOWN
=== END Q31 ===
=== Q32 ===
QUESTION: Who won the election in 2024?
ROUTE kind=none state=UNKNOWN pass_used=0 attempts=0 query_used=
ABSTAIN: UNKNOWN
=== END Q32 ===
```

## Preview transcript (unedited)

```text
=== PREVIEW Q: What is a quagmire?
{"session_id":"realq-pandora","reply":"1. (n.) Soft, wet, miry land, which shakes or yields under the feet. \"A spot surrounded by quagmires, which rendered it difficult of access.\" Palfrey. [Webster's Revised Unabridged Dictionary · 1913 · quagmire]\n2. (n.) An American market clam (Venus mercenaria). It is sold in large quantities, and is highly valued as food. Called also round clam, and hard clam. [Webster's Revised Unabridged Dictionary · 1913 · quagmire]\n3. (n.) A small shallow cup or drinking vessel. [Scot.] [Written also quegh.] [Webster's Revised Unabridged Dictionary · 1913 · quagmire]\nSynonyms: morass, marsh, bog, swamp, fen, slough, to cower, flinch, shrink, quake, tremble, blench, succumb, yield","route":"pandora","source":"websters-1913 · Pandora","status":"source excerpt","ms":14,"generated_tokens":0,"memory_mutations":0,"checkpoint_sha256":"6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38"}
HTTP 200

=== PREVIEW Q: What does Darwin say about natural selection in the Origin of Species?
{"session_id":"realq-pandora","reply":"From 3 sources in Pandora: A System of Logic (Mill); The Descent of Man (Darwin); On the Origin of Species (Darwin)\n\n      competent to appreciate, much less to overcome.\n\n      Mr. Darwins remarkable speculation on the Origin of Species is\n\n      another unimpeachable example of a legitimate hypothesis. What he\n\n      terms natural selection is not only a _vera causa_, but one proved\n\n      to be capable of producing effects of the same kind with those which\n\n      the hypothesis ascribes to it; the question of possibility is\n\n      entirely one of degree. It is unreasonable to accuse Mr. Darwin (as\n\n      has been done) of violating the rules of Induction. The rules of\n\n      Induction are concerned with the conditions of Proof. Mr. Darwin has\n\n      never pretended that his doctrine was proved. He was not bound by\n\n      the rules of Induction, but by those of Hypothesis. And these last\n\n      have seldom been more completely fulfilled. He has opened a path of [A System of Logic (Mill) · 19th c. · pg27942:79618]\n\nMr. Wallaces Contributions to the Theory of Natural Selection, 1870,\n\nin which all the essays referred to in this work are re-published. The\n\nEssay on Man, has been ably criticised by Prof. Claparede, one of the\n\nmost distinguished zoologists in Europe, in an article published in the\n\nBibliotheque Universelle, June 1870. The remark quoted in my text\n\nwill surprise every one who has read Mr. Wallaces celebrated paper on\n\nThe Origin of Human Races Deduced from the Theory of Natural\n\nSelection, originally published in the Anthropological Review, May\n\n1864, p. clviii. I cannot here resist quoting a most just remark by Sir\n\nJ. Lubbock (Prehistoric Times, 1865, p. 479) in reference to this\n\npaper, namely, that Mr. Wallace, with characteristic unselfishness,\n\nascribes it (i.e. the idea of natural selection) unreservedly to Mr.\n\nDarwin, although, as is well known, he struck out the idea [The Descent of Man (Darwin) · 19th c. · pg2300:29450]\n\n  Means of transition.\n\n  Cases of difficulty.\n\n  Natura non facit saltum.\n\n  Organs of small importance.\n\n  Organs not in all cases absolutely perfect.\n\n  The law of Unity of Type and of the Conditions of Existence embraced\n\n  by the theory of Natural Selection.\n\nCHAPTER 7. INSTINCT.\n\n  Instincts comparable with habits, but different in their origin.\n\n  Instincts graduated.\n\n  Aphides and ants.\n\n  Instincts variable.\n\n  Domestic instincts, their origin.\n\n  Natural instincts of the cuckoo, ostrich, and parasitic bees.\n\n  Slave-making ants.\n\n  Hive-bee, its cell-making instinct.\n\n  Difficulties on the theory of the Natural Selection of instincts.\n\n  Neuter or sterile insects.\n\n  Summary.\n\nCHAPTER 8. HYBRIDISM.\n\n  Distinction between the sterility of first crosses and of hybrids.\n\n  Sterility various in degree, not universal, affected by close\n\n  interbreeding, removed by domestication. [On the Origin of Species (Darwin) · 19th c. · pg1228:22375]\n\nInsects, relative size of the cerebral ganglia in; male, appearance of,\n\nbefore the females; pursuit of female, by the males; period of\n\ndevelopment of sexual characters in; secondary sexual characters of;\n\nkept in cages; stridulation.\n\nInsessores, vocal organs of.\n\nInstep, depth of, in soldiers and sailors.\n\nInstinct and intelligence.\n\nInstinct, migratory, vanquishing the maternal.\n\nInstinctive actions, the result of inheritance.\n\nInstinctive impulses, difference of the force; and moral impulses,\n\nalliance of.\n\nInstincts, complex origin of, through natural selection; possible\n\norigin of some; acquired, of domestic animals; variability of the force\n\nof; difference of force between the social and other; utilised for new\n\npurposes.\n\nInstrumental music of birds.\n\nIntellect, influence of, in natural selection in civilised society. [The Descent of Man (Darwin) · 19th c. · pg2300:31312]\n\n 11. GEOGRAPHICAL DISTRIBUTION.\n\n 12. GEOGRAPHICAL DISTRIBUTION_continued_.\n\n 13. MUTUAL AFFINITIES OF ORGANIC BEINGS: MORPHOLOGY:\n\n 14. RECAPITULATION AND CONCLUSION.\n\n INDEX\n\nDETEAILED CONTENTS. ON THE ORIGIN OF SPECIES.\n\nINTRODUCTION.\n\nCHAPTER I. VARIATION UNDER DOMESTICATION.\n\n  Causes of Variability.\n\n  Effects of Habit.\n\n  Correlation of Growth.\n\n  Inheritance.\n\n  Character of Domestic Varieties.\n\n  Difficulty of distinguishing between Varieties and Species.\n\n  Origin of Domestic Varieties from one or more Species.\n\n  Domestic Pigeons, their Differences and Origin.\n\n  Principle of Selection anciently followed, its Effects.\n\n  Methodical and Unconscious Selection.\n\n  Unknown Origin of our Domestic Productions.\n\n  Circumstances favourable to Mans power of Selection.\n\nCHAPTER 2. VARIATION UNDER NATURE.\n\n  Variability.\n\n  Individual Differences.\n\n  Doubtful species. [On the Origin of Species (Darwin) · 19th c. · pg1228:22371]","route":"pandora","source":"Pandora · pg27942, pg2300, pg1228","status":"source excerpt","ms":9,"generated_tokens":0,"memory_mutations":0,"checkpoint_sha256":"6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38"}
HTTP 200

=== PREVIEW Q: What is the story of the fox and the grapes in Aesop?
{"session_id":"realq-pandora","reply":"From 3 sources in Pandora: Three Hundred Aesop's Fables; Ornithological Biography, Vol. 1 (Audubon); More English Fairy Tales (Jacobs)\nThese sources are from different eras (ancient (trans. 19th c.); 19th c.) and may reflect the knowledge of their time; they are shown together, not merged.\n\nsuccessfully with the hugest beasts, should perish myself from this\n\nspider, the most inconsiderable of insects!\n\nThe Fox and the Grapes\n\nA FAMISHED FOX saw some clusters of ripe black grapes hanging from a\n\ntrellised vine. She resorted to all her tricks to get at them, but\n\nwearied herself in vain, for she could not reach them. At last she\n\nturned away, hiding her disappointment and saying: The Grapes are\n\nsour, and not ripe as I thought.\n\nThe Walnut-Tree\n\nA WALNUT TREE standing by the roadside bore an abundant crop of fruit.\n\nFor the sake of the nuts, the passers-by broke its branches with stones\n\nand sticks. The Walnut-Tree piteously exclaimed, O wretched me! that\n\nthose whom I cheer with my fruit should repay me with these painful\n\nrequitals!\n\nThe Kid and the Wolf\n\nA KID, returning without protection from the pasture, was pursued by a [Three Hundred Aesop's Fables · ancient (trans. 19th c.) · pg21:1818]\n\nI have found their crops distended with the leaves of the Kalmia, have\n\nnever felt the least inconvenience after eating them, nor even perceived\n\nany difference of taste in their flesh. I suspect it is only when the\n\nbirds have been kept a long time undrawn and unplucked, that the flesh\n\nbecomes impregnated with the juice of these leaves.\n\nThe food of this species consists of seeds and berries of all kinds,\n\naccording to the season. It also feeds on the leaves of several species\n\nof evergreens, although these are only resorted to when other food has\n\nbecome scarce. They are particularly fond of fox-grapes and winter-grapes,\n\nas well as strawberries and dewberries. To procure the latter, they\n\nissue from the groves of the Kentucky Barrens, and often stray to the\n\ndistance of a mile. They roost on trees, amongst the thickest parts of [Ornithological Biography, Vol. 1 (Audubon) · 19th c. · pg56989:90870]\n\n_Remarks._--This remarkable variant raises the question whether Southey\n\ndid anything more than transform Scrapefoot into his naughty old woman,\n\nwho in her turn has been transformed by popular tradition into the\n\nnaughty girl Silver-hair. Mr. Nutt ingeniously suggests that Southey\n\nheard the story told of an old vixen, and mistook the rustic name of a\n\nfemale fox for the metaphorical application to women of fox-like temper.\n\nMrs. H.'s version to my mind has all the marks of priority. It is\n\nthroughout an animal tale, the touch at the end of the shaking the paws\n\nand the name Scrapefoot are too _volkstmlich_ to have been conscious\n\nvariations on Southey's tale. In introducing the story in his _Doctor_,\n\nthe poet laureate did not claim to do more than repeat a popular tale. I\n\nthink that there can be little doubt that in Mrs. H.'s version we have [More English Fairy Tales (Jacobs) · 19th c. · pg14241:69042]\n\n The Crow and the Pitcher\n\n The Thief and the Innkeeper\n\n The Hart and the Vine\n\n The Gnat and the Lion\n\n The Fox and the Grapes\n\n The Walnut-Tree\n\n The Kid and the Wolf\n\n The Monkey and the Dolphin\n\n The Horse and the Stag\n\n The Jackdaw and the Doves\n\n The Fox and the Monkey\n\n The Man and His Wife\n\n The Man, the Horse, the Ox, and the Dog\n\n The Thief and the Housedog\n\n The Apes and the Two Travelers\n\n The Fox and the Lion\n\n The Weasel and the Mice\n\n The Boy Bathing\n\n The Peacock and Juno\n\n The Wolf and the Shepherd\n\n The Hares and the Lions\n\n The Seller of Images\n\n The Hawk and the Nightingale\n\n The Lark and Her Young Ones\n\n The Dog, the Cock, and the Fox\n\n The Geese and the Cranes\n\n The Ass and the Wolf\n\n The Goat and the Ass\n\n The Lion and the Bull\n\n The Fox and the Mask\n\n The Grasshopper and the Owl\n\n The Fowler and the Viper\n\n The Horse and the Ass\n\n The Lion and the Three Bulls [Three Hundred Aesop's Fables · ancient (trans. 19th c.) · pg21:1645]\n\n The Fishermen\n\n The Flea and the Man\n\n The Flea and the Ox\n\n The Flea and the Wrestler\n\n The Flies and the Honey-Pot\n\n The Fly and the Draught-Mule\n\n The Fowler and the Viper\n\n The Fox and the Bramble\n\n The Fox and the Crane\n\n The Fox and the Crow\n\n The Fox and the Goat\n\n The Fox and the Grapes\n\n The Fox and the Hedgehog\n\n The Fox and the Leopard\n\n The Fox and the Lion\n\n The Fox and the Lion\n\n The Fox and the Mask\n\n The Fox and the Monkey\n\n The Fox and the Monkey\n\n The Fox and the Woodcutter\n\n The Fox Who Had Lost His Tail\n\n The Frogs Asking for a King\n\n The Frogs Complaint Against the Sun\n\n The Gamecocks and the Partridge\n\n The Geese and the Cranes\n\n The Gnat and the Bull\n\n The Gnat and the Lion\n\n The Goat and the Ass\n\n The Goat and the Goatherd\n\n The Goatherd and the Wild Goats\n\n The Goods and the Ills\n\n The Grasshopper and the Owl\n\n The Hare and the Hound\n\n The Hare and the Tortoise [Three Hundred Aesop's Fables · ancient (trans. 19th c.) · pg21:1914]","route":"pandora","source":"Pandora · pg21, pg56989, pg14241","status":"source excerpt","ms":10,"generated_tokens":0,"memory_mutations":0,"checkpoint_sha256":"6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38"}
HTTP 200

=== PREVIEW Q: How does email work on the internet?
{"session_id":"realq-pandora","reply":"Produced by Chuck Greif and the Online Distributed\n\nProofreading Team at http://www.pgdp.net (This file was\n\nproduced from images available at The Internet Archive)\n\n                           Montezuma Edition\n\n                   THE WORKS OF WILLIAM H. PRESCOTT\n\n                          TWENTY-TWO VOLUMES\n\n                                VOL. I\n\n_The Montezuma Edition of William H. Prescotts Works is limited to one\n\n                  thousand copies, of which this is_\n\n                                No. 345\n\n                            [Illustration:\n\n             _Copyright 1904, by J. B. Lippincott Company_\n\n                         _Goupil & C., Paris_\n\n                                   ]\n\n                          _Montezuma Edition_\n\n                            HISTORY OF THE\n\n                          Conquest of Mexico\n\n                                  BY [History of the Conquest of Mexico, Vol. 1 (Prescott) · 19th c. · pg59755:97756]","route":"pandora","source":"Pandora · pg59755","status":"source excerpt","ms":9,"generated_tokens":0,"memory_mutations":0,"checkpoint_sha256":"6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38"}
HTTP 200

=== PREVIEW Q: Define electricity
{"session_id":"realq-pandora","reply":"Pandora was searched and holds no supporting evidence for that question (UNKNOWN). You can attach a source or tell me a fact to remember.","route":"pandora-unknown","source":"Pandora","status":"unknown","ms":10,"generated_tokens":0,"memory_mutations":0,"checkpoint_sha256":"6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38"}
HTTP 200

=== UNAUTH CHECK
{"error":"authorization required"}
HTTP 401
{"error":"authorization required"}
HTTP 401
```
