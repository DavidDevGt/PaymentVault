-- Validation Rules
-- Business logic for transaction validation

Rules = {
  -- Maximum single transaction amount
  max_single_transaction = 1000000.00,

  -- Minimum transaction amount
  min_single_transaction = 0.01,

  -- Category-specific rules
  category_rules = {
    rent = {
      max_frequency = "monthly",
      expected_day = 30,
      variance = 3,
    },
    salary = {
      max_frequency = "monthly",
      expected_day = 30,
      variance = 3,
    }
  }
}

-- Main validation function
-- Returns: {valid=true/false, errors={...}, warnings={...}}
function validate_transaction(tx)
  local errors = {}
  local warnings = {}

  -- Check required fields
  if not tx.amount or tx.amount == 0 then
    table.insert(errors, "Amount cannot be zero")
  end

  if not tx.category then
    table.insert(errors, "Category is required")
  end

  if not tx.type then
    table.insert(errors, "Type is required")
  end

  -- Check amount limits
  if tx.amount and math.abs(tx.amount) > Rules.max_single_transaction then
    table.insert(errors, "Amount exceeds maximum allowed transaction")
  end

  if tx.amount and math.abs(tx.amount) < Rules.min_single_transaction then
    table.insert(errors, "Amount below minimum transaction")
  end

  -- Validate category
  if tx.category and tx.type then
    if not is_valid_category(tx.category, tx.type) then
      table.insert(errors, "Invalid category '" .. tx.category .. "' for type '" .. tx.type .. "'")
    end
  end

  -- Type validation
  if tx.type then
    if tx.type ~= "income" and tx.type ~= "expense" and tx.type ~= "adjustment" then
      table.insert(errors, "Invalid transaction type: " .. tx.type)
    end
  end

  -- Warning: large expense
  if tx.amount and tx.amount < 0 and math.abs(tx.amount) > 100000 then
    table.insert(warnings, "Large expense detected: " .. math.abs(tx.amount))
  end

  return {
    valid = #errors == 0,
    errors = errors,
    warnings = warnings,
    error_count = #errors,
    warning_count = #warnings
  }
end

return Rules
