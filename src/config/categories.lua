-- Categories Configuration
-- Defines all valid transaction categories with metadata

Categories = {
  income = {
    salary = {
      color = "#51cf66",
      description = "Main salary",
    },
    freelance = {
      color = "#74c0fc",
      description = "Freelance income",
    },
    bonus = {
      color = "#a8e6cf",
      description = "Bonuses and rewards",
    },
  },
  expense = {
    rent = {
      color = "#ff6b6b",
      description = "Housing/Rent",
    },
    groceries = {
      color = "#ffd43b",
      description = "Food and groceries",
    },
    utilities = {
      color = "#ff922b",
      description = "Electricity, water, gas",
    },
    transport = {
      color = "#a78bfa",
      description = "Transportation",
    },
    health = {
      color = "#f472b6",
      description = "Medical and health",
    },
    education = {
      color = "#60a5fa",
      description = "Books and courses",
    },
    entertainment = {
      color = "#ec4899",
      description = "Movies, games, hobbies",
    },
    insurance = {
      color = "#8b5cf6",
      description = "Insurance payments",
    },
  }
}

-- Validation: check if category exists
function is_valid_category(category, type)
  if not category or not type then
    return false
  end
  if not Categories[type] then
    return false
  end
  return Categories[type][category] ~= nil
end

return Categories
