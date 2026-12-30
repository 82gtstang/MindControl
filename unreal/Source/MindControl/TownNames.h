#pragma once

// Ordered by permanent spawn slots, never by merchant stock, player save or spawn order.
namespace TownNames
{
inline constexpr const char* Streets[]={
 // The first sixteen are the city patrols.
 "Osric Pike","Ansel Locke","Edric Marsh","Hugh Tanner","Rowan Flint","Alys Ward",
 "Godwin Beck","Giles Croft","Hilda Crane","Thom Rook","Ulric Holt","Reeve March",
 "Cuthbert Dale","Wren Ash","Alaric West","Sigrid Bell",
 "Edith Cooper","Nell Birch","Bess Weaver","Silas Wren","Felix Firth","Brida Moss",
 "Walter Thorne","Mabel Cartwright","Kit Oak","Celia North","Will Wain","Alice Reed",
 "Gilbert Wells","Aster Grey","Crispin Hay","Hester Crow","Otis Bray","Marian Vale",
 "Hob Miller","Frida Long","Elin Green","Agnes Hall","Maud Drake","Piers Hunt",
 "Ada Hale","Linnet Lane","Robin Quill","Cora Holt","Ben Orchard","Faye Snow",
 "Matilda Shaw","Isolde Dale","Martin Ford","Willa Pine"
};
inline constexpr const char* Sellers[]={
 "Elspeth Loom","Odo Mercer","Ambrose Sage","Hugo Cooper","Rosamund Rue","Anne Lark","Simon Bray","Joan Fenn"
};
// Each row lists four stalls and nine shoppers or watchmen in market order.
inline constexpr const char* District[][13]={
 // Stonebrook
 {"Colin Kiln","Aldwin Mason","Elric Chalk","Wat Stone",
  "Ralph Beck","Milly West","Rolf Hale","Emma Slate","Edwin Brook","Harry Ford","Hettie Pool","Della Reed","Roger Hill"},
 // Cliffhaven
 {"Conrad Gull","Avis Gale","Ivy Salt","Lucy Strand",
  "Percy Cliff","Eve Dorn","Lewis Ward","Mina Hart","Simon Wind","Ruben Tay","Ida Shell","Nell Webb","Hal Archer"},
 // Rivermere
 {"Fiona Wick","Lysa Clay","Tobias Nash","Cedric Rowe",
  "Hugh Drake","Grace Wade","Ronan Bridge","Alice Lake","Henric Pike","Lew Fisher","Jane Eel","Adele Waters","Alan Banks"},
 // Oakridge
 {"Hazel Wood","Berta Ash","Edmund Oak","Lydia Moss",
  "Otto Branch","Gwen Field","Geoffrey Dell","Winnie Root","Evan Hunt","Guy Hurst","Ellen Thorn","Rose Fern","Oswald Heath"},
 // Greenmarket
 {"Etta Pease","Matthew Bale","Giles Finch","Roland Rye",
  "Peter Green","Iris Mill","William Park","Ada Bean","Basil Mead","Morgan Pear","Alba Lane","Elsie Wheat","Hector Moss"},
 // Saltmere
 {"Ansel Tide","Lily Gale","Cecily Bay","Tilda Pearl",
  "Bart Keel","Florence Hull","David Holt","Kate Rill","Philip Bell","Felix Tarr","Molly Cain","Bree West","Arden Shore"},
 // Lakeford
 {"Rosa Marsh","Mabel Rush","Edgar Voss","Henry Pike",
  "Gil Reed","Hilda Dove","Hugh Stone","Ursula Lake","Oliver Ebb","Bryn Trout","Edith Rose","Joan Brook","Ewan Ford"},
 // Northwind
 {"Freya Frost","Astrid Snow","Ivar Horn","Inga Wolf",
  "Olof Gray","Yrsa Birch","Sven Ward","Greta Pine","Leofric Gale","Axel Fell","Signe Vale","Helga Moss","Erik Hail"}
};
inline constexpr const char* Gate[]={"Baldwin Knott","Tristan Wall","Wilfred Bell"};
inline constexpr const char* Merchant="Elias Penn";
inline constexpr const char* Apothecary="Alwyn Sage";
inline constexpr const char* Keeper="Harlan Hart";
}
