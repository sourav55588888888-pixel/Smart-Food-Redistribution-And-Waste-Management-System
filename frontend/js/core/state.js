const state = {
  view: "overview",
  ngoId: localStorage.getItem("fb_ngo") || "",
  ngos: [],
  orderItem: null,
};


export { state };
